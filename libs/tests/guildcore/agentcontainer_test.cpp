#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <gtest/gtest.h>

#include "claudecpp/command/claude.h"
#include "guildcore/agent/agentcontainer.h"
#include "qtprinters.h"

class AgentContainerTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        const QString name
            = QString::fromLatin1(::testing::UnitTest::GetInstance()->current_test_info()->name());
        root = QDir(QStringLiteral(GUILD_TEST_SCRATCH_DIR))
                   .filePath(QStringLiteral("container-") + name);
        QDir(root).removeRecursively();
        QDir().mkpath(root + QStringLiteral("/agents/john"));
    }

    void TearDown() override { QDir(root).removeRecursively(); }

    void makeSharedSkills() { QDir().mkpath(root + QStringLiteral("/.claude/skills")); }

    void makeSharedPrompts() { QDir().mkpath(root + QStringLiteral("/CLAUDE.d")); }

    void makeTasks() { QDir().mkpath(root + QStringLiteral("/tasks/open")); }

    void makeSession()
    {
        const QString file = container().sessionFile();
        QDir().mkpath(QFileInfo(file).path());
        QFile transcript(file);
        transcript.open(QIODevice::WriteOnly);
        transcript.close();
    }

    AgentContainer container() const
    {
        const Workspace workspace(root);
        return AgentContainer(workspace, workspace.agent(QStringLiteral("john")),
                              QStringLiteral("guild-agent:latest"));
    }

    QString root;
};

TEST_F(AgentContainerTest, Name_IsDerivedFromTheAgent)
{
    EXPECT_EQ(container().name(), QStringLiteral("guild-john"));
}

TEST_F(AgentContainerTest, Create_MountsTheAgentDirectoryAndSleeps)
{
    EXPECT_EQ(container().createCommand().arguments(),
              QStringList({ "run",
                            "--detach",
                            "--name",
                            "guild-john",
                            "--env",
                            "HOME=/home/agent",
                            "--env",
                            "CLAUDE_CODE_OAUTH_TOKEN",
                            "--volume",
                            root + "/agents/john:/work",
                            "--volume",
                            root + "/agents/john/home:/home/agent",
                            "--workdir",
                            "/work",
                            "--cap-drop",
                            "ALL",
                            "--security-opt",
                            "no-new-privileges",
                            "guild-agent:latest",
                            "sleep",
                            "infinity" }));
}

TEST_F(AgentContainerTest, Create_MountsTheSharedPoolReadOnlyWhenItExists)
{
    makeSharedSkills();

    EXPECT_TRUE(container().createCommand().arguments().contains(
        root + "/.claude/skills:/guild/.claude/skills:ro"));
}

TEST_F(AgentContainerTest, Create_MountsTheSharedPromptsReadOnlyWhenTheyExist)
{
    makeSharedPrompts();

    EXPECT_TRUE(
        container().createCommand().arguments().contains(root + "/CLAUDE.d:/guild/CLAUDE.d:ro"));
}

TEST_F(AgentContainerTest, Create_MountsTheTasksWritableSoAnAgentCanFileThem)
{
    makeTasks();

    const QStringList arguments = container().createCommand().arguments();

    EXPECT_TRUE(arguments.contains(root + "/tasks:/guild/tasks"));
    EXPECT_FALSE(arguments.contains(root + "/tasks:/guild/tasks:ro"));
}

TEST_F(AgentContainerTest, Create_SkipsTheSharedPoolWhenThereIsNone)
{
    const QStringList arguments = container().createCommand().arguments();

    EXPECT_EQ(arguments.count(QStringLiteral("--volume")), 2);
}

TEST_F(AgentContainerTest, Create_NeverPutsTheTokenValueInArgv)
{
    for (const QString& argument : container().createCommand().arguments())
    {
        EXPECT_FALSE(argument.contains(QStringLiteral("CLAUDE_CODE_OAUTH_TOKEN=")));
    }
}

TEST_F(AgentContainerTest, Exec_NeverPutsTheTokenValueInArgv)
{
    Claude claude;

    for (const QString& argument : container().execCommand(claude).arguments())
    {
        EXPECT_FALSE(argument.contains(QStringLiteral("CLAUDE_CODE_OAUTH_TOKEN=")));
    }
}

TEST_F(AgentContainerTest, Exec_WrapsTheCommandInTheAgentsContainer)
{
    Claude claude;
    claude.print().outputFormat(OutputFormat::StreamJson).verbose();

    EXPECT_EQ(container().execCommand(claude).arguments(),
              QStringList({ "exec", "--interactive", "--workdir", "/work", "--env",
                            "CLAUDE_CODE_OAUTH_TOKEN", "guild-john", "claude", "--print",
                            "--verbose", "--output-format", "stream-json" }));
}

TEST_F(AgentContainerTest, SharedDirectory_IsWhatAddDirShouldName)
{
    makeSharedSkills();

    const AgentContainer agent = container();

    EXPECT_TRUE(agent.createCommand().arguments().contains(
        root + "/.claude/skills:" + agent.sharedDirectory() + "/.claude/skills:ro"));
}

TEST_F(AgentContainerTest, SessionFile_IsTheTranscriptClaudeKeepsUnderTheAgentsHome)
{
    const QString expected = root + QStringLiteral("/agents/john/home/.claude/projects/-work/")
        + Workspace(root).agent(QStringLiteral("john")).sessionId() + QStringLiteral(".jsonl");

    EXPECT_EQ(container().sessionFile(), expected);
    EXPECT_FALSE(container().hasSession());
}

TEST_F(AgentContainerTest, HasSession_OnceTheTranscriptExists)
{
    makeSession();

    EXPECT_TRUE(container().hasSession());
}

TEST_F(AgentContainerTest, ImageFromEnvironment_FallsBackToTheDefault)
{
    const QByteArray previous = qgetenv("GUILD_IMAGE");
    const bool wasSet = qEnvironmentVariableIsSet("GUILD_IMAGE");

    qunsetenv("GUILD_IMAGE");
    EXPECT_EQ(AgentContainer::imageFromEnvironment(), QStringLiteral("guild-agent:latest"));

    qputenv("GUILD_IMAGE", "guild-agent:dev");
    EXPECT_EQ(AgentContainer::imageFromEnvironment(), QStringLiteral("guild-agent:dev"));

    if (wasSet)
    {
        qputenv("GUILD_IMAGE", previous);
    }
    else
    {
        qunsetenv("GUILD_IMAGE");
    }
}
