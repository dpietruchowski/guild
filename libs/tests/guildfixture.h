#pragma once
#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <gtest/gtest.h>

#include "guildcore/agent/mailbox.h"
#include "guildcore/agent/statusquery.h"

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
