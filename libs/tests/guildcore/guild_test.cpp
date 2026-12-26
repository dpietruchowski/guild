#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTest>
#include <gtest/gtest.h>

#include "guildcore/agent/mailbox.h"
#include "guildcore/agent/statusquery.h"
#include "guildcore/guild.h"
#include "qtprinters.h"

class GuildTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        const QString name
            = QString::fromLatin1(::testing::UnitTest::GetInstance()->current_test_info()->name());
        root = QDir(QStringLiteral(GUILD_TEST_SCRATCH_DIR))
                   .filePath(QStringLiteral("guild-") + name);
        QDir(root).removeRecursively();
        QDir().mkpath(root + QStringLiteral("/agents/john"));
        QDir().mkpath(root + QStringLiteral("/bin"));

        writeFakeDocker();

        previousPath = qgetenv("PATH");
        previousToken = qgetenv("CLAUDE_CODE_OAUTH_TOKEN");
        hadToken = qEnvironmentVariableIsSet("CLAUDE_CODE_OAUTH_TOKEN");
        qputenv("PATH", (root + QStringLiteral("/bin:")).toUtf8() + previousPath);
        qputenv("CLAUDE_CODE_OAUTH_TOKEN", "test-token");
        qunsetenv("GUILD_AGENT");
    }

    void TearDown() override
    {
        qputenv("PATH", previousPath);
        if (hadToken)
        {
            qputenv("CLAUDE_CODE_OAUTH_TOKEN", previousToken);
        }
        else
        {
            qunsetenv("CLAUDE_CODE_OAUTH_TOKEN");
        }
        qunsetenv("GUILD_AGENT");
        QDir(root).removeRecursively();
    }

    void writeFakeDocker()
    {
        const QString script = QStringLiteral("#!/bin/sh\n"
                                              "if [ -e %1/broken ]\n"
                                              "then\n"
                                              "    exit 1\n"
                                              "fi\n"
                                              "if [ \"$1\" = ps ]\n"
                                              "then\n"
                                              "    cat %1/state.txt 2>/dev/null\n"
                                              "    exit 0\n"
                                              "fi\n"
                                              "echo \"$1\" >> %1/calls.txt\n"
                                              ": > %1/argv.txt\n"
                                              "for arg in \"$@\"\n"
                                              "do\n"
                                              "    printf '%s\\n' \"$arg\" >> %1/argv.txt\n"
                                              "done\n")
                                   .arg(root);

        const QString path = root + QStringLiteral("/bin/docker");
        write(QStringLiteral("bin/docker"), script.toUtf8());
        QFile(path).setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    }

    void write(const QString& name, const QByteArray& data,
               QIODevice::OpenMode mode = QIODevice::Truncate)
    {
        QFile file(root + QLatin1Char('/') + name);
        file.open(QIODevice::WriteOnly | mode);
        file.write(data);
    }

    void setContainerState(const QByteArray& state, const QByteArrayList& agents = { "john" })
    {
        QByteArray lines;
        for (const QByteArray& agent : agents)
        {
            lines += "{\"name\":\"guild-" + agent + "\",\"state\":\"" + state + "\"}\n";
        }
        write(QStringLiteral("state.tmp"), lines);
        QFile::remove(root + QStringLiteral("/state.txt"));
        QFile::rename(root + QStringLiteral("/state.tmp"), root + QStringLiteral("/state.txt"));
    }

    AgentStatus statusOfJohn() const
    {
        StatusQuery query((Workspace(root)));
        QSignalSpy finished(&query, &StatusQuery::finished);
        query.start();
        if (finished.isEmpty())
        {
            finished.wait();
        }
        return finished.value(0).value(0).value<QList<AgentStatus>>().value(0);
    }

    QStringList recordedArguments() const
    {
        return readFile(QStringLiteral("argv.txt")).split('\n');
    }

    QStringList recordedCalls() const { return readFile(QStringLiteral("calls.txt")).split('\n'); }

    QString readFile(const QString& name) const
    {
        QFile file(root + QLatin1Char('/') + name);
        if (!file.open(QIODevice::ReadOnly))
        {
            return QString();
        }
        return QString::fromUtf8(file.readAll()).trimmed();
    }

    QStringList queue() const
    {
        return QDir(root + QStringLiteral("/agents/john/mailbox/inbox"))
            .entryList(QDir::Files, QDir::Name);
    }

    void appendLog(const QByteArray& line)
    {
        ASSERT_TRUE(Mailbox(root + QStringLiteral("/agents/john/mailbox")).prepare());
        write(QStringLiteral("agents/john/mailbox/log.jsonl"), line + '\n', QIODevice::Append);
    }

    void appendEvent(const QByteArray& event, const QString& message, int exitCode = 0)
    {
        appendLog("{\"type\":\"guild\",\"event\":\"" + event + "\",\"message\":\""
                  + message.toUtf8() + "\",\"exitCode\":" + QByteArray::number(exitCode) + "}");
    }

    QString root;
    QByteArray previousPath;
    QByteArray previousToken;
    bool hadToken = false;
};

TEST_F(GuildTest, Agents_ComeFromTheWorkspace)
{
    QDir().mkpath(root + QStringLiteral("/agents/kate"));

    Guild guild((Workspace(root)));

    EXPECT_EQ(guild.agents(), QStringList({ "john", "kate" }));
}

TEST_F(GuildTest, Up_StartsTheWorkerDetached)
{
    const Guild guild((Workspace(root)));
    const auto operation = guild.up(QStringLiteral("john"));
    QSignalSpy finished(operation.get(), &Operation::finished);

    operation->start();

    ASSERT_TRUE(finished.wait());
    const QStringList arguments = recordedArguments();
    EXPECT_EQ(arguments.first(), QStringLiteral("run"));
    EXPECT_TRUE(arguments.contains(QStringLiteral("--detach")));
    EXPECT_TRUE(arguments.contains(QStringLiteral("guild-john")));
    EXPECT_TRUE(arguments.contains(QStringLiteral("guild-worker")));
    EXPECT_TRUE(arguments.contains(QStringLiteral("stream-json")));
    EXPECT_TRUE(arguments.contains(root + "/agents/john:/work"));
}

TEST_F(GuildTest, Up_AllowsEverythingTheDenyListDoesNotForbid)
{
    const Guild guild((Workspace(root)));
    const auto operation = guild.up(QStringLiteral("john"));
    QSignalSpy finished(operation.get(), &Operation::finished);

    operation->start();

    ASSERT_TRUE(finished.wait());
    const QStringList arguments = recordedArguments();
    const int mode = arguments.indexOf(QStringLiteral("--permission-mode"));
    ASSERT_NE(mode, -1);
    EXPECT_EQ(arguments.at(mode + 1), QStringLiteral("bypassPermissions"));
    EXPECT_FALSE(arguments.contains(QStringLiteral("--dangerously-skip-permissions")));

    const int directory = arguments.indexOf(QStringLiteral("--add-dir"));
    ASSERT_NE(directory, -1);
    EXPECT_EQ(arguments.at(directory + 1), QStringLiteral("/"));
    EXPECT_FALSE(arguments.contains(QStringLiteral("/guild")));
}

TEST_F(GuildTest, Up_WithASharedPool_NamesItWithAddDir)
{
    QDir().mkpath(root + QStringLiteral("/.claude/skills"));

    const Guild guild((Workspace(root)));
    const auto operation = guild.up(QStringLiteral("john"));
    QSignalSpy finished(operation.get(), &Operation::finished);

    operation->start();

    ASSERT_TRUE(finished.wait());
    const QStringList arguments = recordedArguments();
    const int flag = arguments.indexOf(QStringLiteral("--add-dir"));
    ASSERT_NE(flag, -1);
    EXPECT_EQ(arguments.at(flag + 1), QStringLiteral("/"));
    EXPECT_EQ(arguments.at(flag + 2), QStringLiteral("/guild"));
}

TEST_F(GuildTest, Up_CreatesTheMountedDirectoriesBeforeDockerCan)
{
    const Guild guild((Workspace(root)));
    const auto operation = guild.up(QStringLiteral("john"));
    QSignalSpy finished(operation.get(), &Operation::finished);

    operation->start();

    ASSERT_TRUE(finished.wait());
    EXPECT_TRUE(QFileInfo(root + QStringLiteral("/agents/john/home")).isDir());
    EXPECT_TRUE(QFileInfo(root + QStringLiteral("/agents/john/mailbox/inbox")).isDir());
    EXPECT_TRUE(recordedArguments().contains(root + "/agents/john/home:/home/agent"));
}

TEST_F(GuildTest, Up_CreatesTheInboxesOfTheTeammatesBeforeDockerCan)
{
    QDir().mkpath(root + QStringLiteral("/agents/kate"));
    const Guild guild((Workspace(root)));
    const auto operation = guild.up(QStringLiteral("john"));
    QSignalSpy finished(operation.get(), &Operation::finished);

    operation->start();

    ASSERT_TRUE(finished.wait());
    EXPECT_TRUE(QFileInfo(root + QStringLiteral("/agents/kate/mailbox/inbox")).isDir());
}

TEST_F(GuildTest, Up_TrustsTheWorkdirSoTheAgentsSettingsApply)
{
    const Guild guild((Workspace(root)));
    const auto operation = guild.up(QStringLiteral("john"));
    QSignalSpy finished(operation.get(), &Operation::finished);

    operation->start();

    ASSERT_TRUE(finished.wait());
    QFile config(root + QStringLiteral("/agents/john/home/.claude.json"));
    ASSERT_TRUE(config.open(QIODevice::ReadOnly));

    const QJsonObject projects = QJsonDocument::fromJson(config.readAll())
                                     .object()
                                     .value(QStringLiteral("projects"))
                                     .toObject();

    EXPECT_TRUE(projects.value(QStringLiteral("/work"))
                    .toObject()
                    .value(QStringLiteral("hasTrustDialogAccepted"))
                    .toBool());
}

TEST_F(GuildTest, Up_ReplacesAStoppedContainer)
{
    setContainerState("exited");

    const Guild guild((Workspace(root)));
    const auto operation = guild.up(QStringLiteral("john"));
    QSignalSpy finished(operation.get(), &Operation::finished);

    operation->start();

    ASSERT_TRUE(finished.wait());
    EXPECT_EQ(recordedCalls(), QStringList({ "rm", "run" }));
}

TEST_F(GuildTest, Up_LeavesARunningContainerAlone)
{
    setContainerState("running");
    qputenv("CLAUDE_CODE_OAUTH_TOKEN", "");

    const Guild guild((Workspace(root)));
    const auto operation = guild.up(QStringLiteral("john"));
    QSignalSpy finished(operation.get(), &Operation::finished);

    operation->start();

    ASSERT_TRUE(finished.wait());
    EXPECT_EQ(finished.at(0).at(0).toInt(), 0);
    EXPECT_FALSE(QFile::exists(root + QStringLiteral("/calls.txt")));
}

TEST_F(GuildTest, Up_WithAnEmptyToken_SaysSo)
{
    qputenv("CLAUDE_CODE_OAUTH_TOKEN", "");

    const Guild guild((Workspace(root)));
    const auto operation = guild.up(QStringLiteral("john"));
    QSignalSpy failed(operation.get(), &Operation::failed);

    operation->start();

    ASSERT_TRUE(failed.wait());
    EXPECT_TRUE(failed.at(0).at(0).toString().startsWith("CLAUDE_CODE_OAUTH_TOKEN is not set"));
    EXPECT_FALSE(QFile::exists(root + QStringLiteral("/calls.txt")));
}

TEST_F(GuildTest, Up_WhenDockerDoesNotAnswer_StartsNothing)
{
    write(QStringLiteral("broken"), QByteArray());

    const Guild guild((Workspace(root)));
    const auto operation = guild.up(QStringLiteral("john"));
    QSignalSpy failed(operation.get(), &Operation::failed);

    operation->start();

    ASSERT_TRUE(failed.wait());
    EXPECT_EQ(failed.at(0).at(0).toString(), QStringLiteral("docker does not answer"));
}

TEST_F(GuildTest, Down_StopsEveryNamedAgent)
{
    QDir().mkpath(root + QStringLiteral("/agents/kate"));
    setContainerState("running", { "john", "kate" });

    const Guild guild((Workspace(root)));
    const auto operation = guild.down({ QStringLiteral("john"), QStringLiteral("kate") });
    QSignalSpy finished(operation.get(), &Operation::finished);

    operation->start();

    ASSERT_TRUE(finished.wait());
    EXPECT_EQ(recordedArguments(), QStringList({ "stop", "guild-john", "guild-kate" }));
}

TEST_F(GuildTest, Down_WithoutAContainer_HasNothingToDo)
{
    const Guild guild((Workspace(root)));
    const auto operation = guild.down({ QStringLiteral("john") });
    QSignalSpy finished(operation.get(), &Operation::finished);

    operation->start();

    ASSERT_TRUE(finished.wait());
    EXPECT_FALSE(QFile::exists(root + QStringLiteral("/calls.txt")));
}

TEST_F(GuildTest, Send_QueuesWithoutTouchingDocker)
{
    const Guild guild((Workspace(root)));

    EXPECT_TRUE(guild.send(QStringLiteral("john"), QStringLiteral("hello")));

    ASSERT_EQ(queue().size(), 1);
    EXPECT_EQ(readFile(QStringLiteral("agents/john/mailbox/inbox/") + queue().first()),
              QStringLiteral("hello"));
    EXPECT_FALSE(QFile::exists(root + QStringLiteral("/calls.txt")));
}

TEST_F(GuildTest, Send_FromAnAgent_IsSigned)
{
    qputenv("GUILD_AGENT", "kate");
    const Guild guild((Workspace(root)));

    ASSERT_TRUE(guild.send(QStringLiteral("john"), QStringLiteral("/clear")));

    ASSERT_EQ(queue().size(), 1);
    EXPECT_EQ(readFile(QStringLiteral("agents/john/mailbox/inbox/") + queue().first()),
              QStringLiteral("[from: kate]\n\n/clear"));
}

TEST_F(GuildTest, Status_TellsWorkingFromIdleFromStopped)
{
    const Guild guild((Workspace(root)));
    ASSERT_TRUE(guild.send(QStringLiteral("john"), QStringLiteral("hello")));

    EXPECT_EQ(statusOfJohn().state, AgentState::Stopped);
    EXPECT_EQ(statusOfJohn().queued, 1);

    setContainerState("running");
    EXPECT_EQ(statusOfJohn().state, AgentState::Idle);

    ASSERT_TRUE(Mailbox(root + QStringLiteral("/agents/john/mailbox")).prepare());
    write(QStringLiteral("agents/john/mailbox/working/1"), "hello");
    EXPECT_EQ(statusOfJohn().state, AgentState::Working);

    write(QStringLiteral("broken"), QByteArray());
    EXPECT_EQ(statusOfJohn().state, AgentState::Unknown);
}

TEST_F(GuildTest, Run_ShowsItsOwnTurnOnly)
{
    setContainerState("running");
    appendLog(R"({"type":"assistant","index":1})");

    const Guild guild((Workspace(root)));
    const auto operation = guild.run(QStringLiteral("john"), QStringLiteral("hello"));
    QSignalSpy messages(operation.get(), &Operation::messageReceived);
    QSignalSpy finished(operation.get(), &Operation::finished);

    operation->start();
    ASSERT_TRUE(QTest::qWaitFor([this]() { return queue().size() == 1; }));
    const QString message = queue().first();

    appendLog(R"({"type":"assistant","index":2})");
    appendEvent("finished", QStringLiteral("someone-else"));
    appendEvent("started", message);
    appendLog(R"({"type":"assistant","index":3})");
    appendEvent("finished", message, 3);
    appendLog(R"({"type":"assistant","index":4})");

    ASSERT_TRUE(finished.wait());
    EXPECT_EQ(finished.at(0).at(0).toInt(), 3);
    ASSERT_EQ(messages.count(), 3);
    EXPECT_EQ(messages.at(1).at(0).toJsonObject().value("index").toInt(), 3);
}

TEST_F(GuildTest, Run_WhenTheAgentIsStopped_QueuesNothing)
{
    const Guild guild((Workspace(root)));
    const auto operation = guild.run(QStringLiteral("john"), QStringLiteral("hello"));
    QSignalSpy failed(operation.get(), &Operation::failed);

    operation->start();

    ASSERT_TRUE(failed.wait());
    EXPECT_EQ(failed.at(0).at(0).toString(), QStringLiteral("john is not running"));
    EXPECT_TRUE(queue().isEmpty());
}

TEST_F(GuildTest, Run_WhenTheAgentDiesMidTurn_StopsWaiting)
{
    setContainerState("running");
    const Guild guild((Workspace(root)));
    const auto operation = guild.run(QStringLiteral("john"), QStringLiteral("hello"));
    QSignalSpy failed(operation.get(), &Operation::failed);

    operation->start();
    ASSERT_TRUE(QTest::qWaitFor([this]() { return queue().size() == 1; }));
    setContainerState("exited");

    ASSERT_TRUE(failed.wait());
    EXPECT_EQ(failed.at(0).at(0).toString(),
              QStringLiteral("john stopped before finishing the turn"));
}

TEST_F(GuildTest, Logs_ReplaysEverythingAndEnds)
{
    appendLog(R"({"type":"assistant","index":1})");
    appendLog(R"({"type":"assistant","index":2})");

    const Guild guild((Workspace(root)));
    const auto operation = guild.logs(QStringLiteral("john"), false);
    QSignalSpy messages(operation.get(), &Operation::messageReceived);
    QSignalSpy finished(operation.get(), &Operation::finished);

    operation->start();

    EXPECT_EQ(messages.count(), 2);
    EXPECT_EQ(finished.count(), 1);
}

TEST_F(GuildTest, Logs_Following_SeesWhatComesLater)
{
    const Guild guild((Workspace(root)));
    const auto operation = guild.logs(QStringLiteral("john"), true);
    QSignalSpy messages(operation.get(), &Operation::messageReceived);
    QSignalSpy finished(operation.get(), &Operation::finished);

    operation->start();
    appendLog(R"({"type":"assistant","index":1})");

    ASSERT_TRUE(messages.wait());
    EXPECT_EQ(finished.count(), 0);
}

TEST_F(GuildTest, UnknownAgent_FailsWithoutRunningAnything)
{
    const Guild guild((Workspace(root)));
    const auto operation = guild.run(QStringLiteral("kate"), QStringLiteral("hello"));
    QSignalSpy failed(operation.get(), &Operation::failed);

    operation->start();

    ASSERT_EQ(failed.count(), 1);
    EXPECT_EQ(failed.at(0).at(0).toString(), QStringLiteral("unknown agent: kate"));
    EXPECT_FALSE(QFile::exists(root + QStringLiteral("/argv.txt")));
}

TEST_F(GuildTest, AgentNameThatEscapes_IsUnknown)
{
    const Guild guild((Workspace(root)));
    const auto operation = guild.run(QStringLiteral("../../john"), QStringLiteral("hello"));
    QSignalSpy failed(operation.get(), &Operation::failed);

    operation->start();

    ASSERT_EQ(failed.count(), 1);
    EXPECT_FALSE(guild.send(QStringLiteral("../../john"), QStringLiteral("hello")));
}

TEST_F(GuildTest, AgentsAreOperatedIndependently)
{
    QDir().mkpath(root + QStringLiteral("/agents/kate"));
    setContainerState("running");

    const Guild guild((Workspace(root)));
    const auto logs = guild.logs(QStringLiteral("john"), true);
    const auto run = guild.run(QStringLiteral("john"), QStringLiteral("hello"));
    const auto up = guild.up(QStringLiteral("kate"));
    QSignalSpy logged(logs.get(), &Operation::messageReceived);
    QSignalSpy runFinished(run.get(), &Operation::finished);
    QSignalSpy upFinished(up.get(), &Operation::finished);

    logs->start();
    run->start();
    up->start();

    ASSERT_TRUE(QTest::qWaitFor([&]() { return upFinished.count() == 1 && queue().size() == 1; }));
    EXPECT_TRUE(recordedArguments().contains(QStringLiteral("guild-kate")));

    const QString message = queue().first();
    appendEvent("started", message);
    appendEvent("finished", message);

    ASSERT_TRUE(QTest::qWaitFor([&]() { return runFinished.count() == 1 && logged.count() == 2; }));
}

TEST_F(GuildTest, Status_CoversEveryAgentWithOneAnswer)
{
    QDir().mkpath(root + QStringLiteral("/agents/kate"));
    setContainerState("running", { "kate", "johnny" });

    StatusQuery query((Workspace(root)));
    QSignalSpy finished(&query, &StatusQuery::finished);
    query.start();
    query.start();

    ASSERT_TRUE(finished.wait());
    const auto statuses = finished.at(0).at(0).value<QList<AgentStatus>>();
    ASSERT_EQ(statuses.size(), 2);
    EXPECT_EQ(statuses.at(0).name, QStringLiteral("john"));
    EXPECT_EQ(statuses.at(0).state, AgentState::Stopped);
    EXPECT_EQ(statuses.at(1).state, AgentState::Idle);
    EXPECT_FALSE(finished.wait(200));
}

TEST_F(GuildTest, Up_WhenTheOldContainerStays_CreatesNothing)
{
    setContainerState("exited");
    write(QStringLiteral("bin/docker"),
          "#!/bin/sh\n[ \"$1\" = ps ] && cat " + root.toUtf8() + "/state.txt && exit 0\n"
              + "echo \"$1\" >> " + root.toUtf8() + "/calls.txt\nexit 1\n");

    const Guild guild((Workspace(root)));
    const auto operation = guild.up(QStringLiteral("john"));
    QSignalSpy failed(operation.get(), &Operation::failed);

    operation->start();

    ASSERT_TRUE(failed.wait());
    EXPECT_EQ(failed.at(0).at(0).toString(),
              QStringLiteral("cannot remove the old container: guild-john"));
    EXPECT_EQ(recordedCalls(), QStringList({ "rm" }));
}
