#include <QTest>
#include <gtest/gtest.h>

#include "guildfixture.h"
#include "guildviewmodels/guildviewmodel.h"
#include "qtprinters.h"

class GuildViewModelTest : public GuildTest
{
protected:
    void SetUp() override
    {
        GuildTest::SetUp();
        QDir().mkpath(root + QStringLiteral("/agents/kate"));
    }

    static bool reaches(const AgentViewModel* agent, const QString& state)
    {
        return QTest::qWaitFor([&]() { return agent->state() == state; });
    }
};

TEST_F(GuildViewModelTest, Agents_AreThereBeforeDockerAnswers)
{
    GuildViewModel guild((Workspace(root)));

    ASSERT_EQ(guild.agents()->rowCount(), 2);
    ASSERT_NE(guild.current(), nullptr);
    EXPECT_EQ(guild.current()->name(), QStringLiteral("john"));
    EXPECT_EQ(guild.current()->state(), QStringLiteral("unknown"));
    EXPECT_TRUE(reaches(guild.current(), QStringLiteral("stopped")));
}

TEST_F(GuildViewModelTest, EmptyWorkspace_HasNoCurrentAgent)
{
    GuildViewModel guild(Workspace(root + QStringLiteral("/nowhere")));

    EXPECT_EQ(guild.current(), nullptr);
    guild.selectNeighbour(1);
    guild.select(QStringLiteral("john"));
    EXPECT_EQ(guild.current(), nullptr);
}

TEST_F(GuildViewModelTest, Agents_FollowTheWorkspace)
{
    GuildViewModel guild((Workspace(root)));
    ASSERT_TRUE(reaches(guild.current(), QStringLiteral("stopped")));

    QDir(root + QStringLiteral("/agents/john")).removeRecursively();
    QDir().mkpath(root + QStringLiteral("/agents/adam"));

    ASSERT_TRUE(
        QTest::qWaitFor([&]() { return guild.agents()->find(QStringLiteral("adam")) != nullptr; }));
    EXPECT_EQ(guild.agents()->rowCount(), 2);
    EXPECT_EQ(guild.agents()->find(QStringLiteral("john")), nullptr);
    ASSERT_NE(guild.current(), nullptr);
    EXPECT_NE(guild.agents()->indexOf(guild.current()), -1);
}

TEST_F(GuildViewModelTest, Send_ShowsTheWaitingMessageAtOnce)
{
    GuildViewModel guild((Workspace(root)));

    EXPECT_FALSE(guild.current()->send(QStringLiteral("  \n")));
    EXPECT_TRUE(guild.current()->send(QStringLiteral(" hello\n")));

    EXPECT_EQ(queue().size(), 1);
    EXPECT_EQ(guild.current()->conversation()->rowCount(), 1);
    EXPECT_TRUE(QTest::qWaitFor([&]() { return guild.current()->queued() == 1; }));
}

TEST_F(GuildViewModelTest, Send_WithoutAccess_SaysSo)
{
    write(QStringLiteral("agents/john/mailbox"), "not a directory");
    GuildViewModel guild((Workspace(root)));

    EXPECT_FALSE(guild.current()->send(QStringLiteral("hello")));
    EXPECT_EQ(guild.current()->error(), QStringLiteral("cannot write to the mailbox of john"));

    guild.current()->dismissError();
    EXPECT_TRUE(guild.current()->error().isEmpty());
}

TEST_F(GuildViewModelTest, Unread_CountsLiveRepliesOfTheOtherAgents)
{
    const QByteArray reply
        = R"({"type":"assistant","message":{"content":[{"type":"text","text":"hi"}]}})";
    appendLog(reply);

    GuildViewModel guild((Workspace(root)));
    AgentViewModel* john = guild.agents()->find(QStringLiteral("john"));
    guild.select(QStringLiteral("kate"));
    EXPECT_EQ(john->unread(), 0);

    appendLog(reply);
    ASSERT_TRUE(QTest::qWaitFor([&]() { return john->unread() == 1; }));

    guild.select(QStringLiteral("john"));
    EXPECT_EQ(john->unread(), 0);

    appendLog(reply);
    ASSERT_TRUE(QTest::qWaitFor([&]() { return john->conversation()->rowCount() == 3; }));
    EXPECT_EQ(john->unread(), 0);
}

TEST_F(GuildViewModelTest, Mail_ShowsUpAtTheSenderToo)
{
    const Mailbox john(root + QStringLiteral("/agents/john/mailbox"));
    john.enqueue(QStringLiteral("[from: kate]\n\nbefore"));
    john.enqueue(QStringLiteral("from the user"));

    GuildViewModel guild((Workspace(root)));
    const ConversationModel* kate = guild.agents()->find(QStringLiteral("kate"))->conversation();
    ASSERT_EQ(kate->rowCount(), 1);
    EXPECT_EQ(kate->data(kate->index(0), ConversationModel::BodyRole).toString(),
              QStringLiteral("before"));

    const QString id = john.enqueue(QStringLiteral("[from: kate]\n\nafter"));
    ASSERT_TRUE(QTest::qWaitFor([&]() { return kate->rowCount() == 2; }));

    appendLog("{\"type\":\"guild\",\"event\":\"started\",\"message\":\"" + id.toUtf8()
              + "\",\"from\":\"kate\",\"text\":\"[from: kate]\\n\\nafter\"}");
    appendLog(R"({"type":"assistant","message":{"content":[{"type":"text","text":"ok"}]}})");
    ASSERT_TRUE(QTest::qWaitFor(
        [&]() {
            return guild.current()->unread() == 0
                && guild.current()->conversation()->rowCount() >= 4;
        }));
    EXPECT_EQ(kate->rowCount(), 2);
}

TEST_F(GuildViewModelTest, Context_IsTheLastCallAndNotTheSumOfTheTurn)
{
    appendEvent("started", QStringLiteral("1"));
    appendLog(R"({"type":"assistant","message":{"usage":{"input_tokens":400},"content":[]}})");
    appendLog(R"({"type":"assistant","message":{"usage":{"input_tokens":500},"content":[]}})");
    appendLog(R"({"type":"result","usage":{"input_tokens":900},)"
              R"("modelUsage":{"m":{"inputTokens":900,"contextWindow":1000}}})");

    GuildViewModel guild((Workspace(root)));
    AgentViewModel* john = guild.current();

    EXPECT_DOUBLE_EQ(john->contextTokens(), 500);
    EXPECT_DOUBLE_EQ(john->contextPercent(), 50);

    appendEvent("started", QStringLiteral("2"));
    appendLog(R"({"type":"result","usage":{}})");
    EXPECT_TRUE(QTest::qWaitFor([&]() { return john->contextTokens() == 0; }));
}

TEST_F(GuildViewModelTest, Start_IsBusyUntilDockerAnswers)
{
    GuildViewModel guild((Workspace(root)));
    AgentViewModel* john = guild.current();
    ASSERT_TRUE(reaches(john, QStringLiteral("stopped")));

    john->start();
    EXPECT_EQ(john->state(), QStringLiteral("starting"));
    EXPECT_TRUE(john->isBusy());
    john->stop();
    EXPECT_EQ(john->state(), QStringLiteral("starting"));

    setContainerState("running");
    ASSERT_TRUE(QTest::qWaitFor([&]() { return !john->isBusy(); }));
    EXPECT_EQ(john->state(), QStringLiteral("idle"));
    EXPECT_FALSE(recordedCalls().contains(QStringLiteral("stop")));

    john->stop();
    EXPECT_EQ(john->state(), QStringLiteral("stopping"));
    setContainerState("exited");
    EXPECT_TRUE(reaches(john, QStringLiteral("stopped")));
}

TEST_F(GuildViewModelTest, Start_ThatFails_ExplainsWhy)
{
    qputenv("CLAUDE_CODE_OAUTH_TOKEN", "");
    GuildViewModel guild((Workspace(root)));
    AgentViewModel* john = guild.current();

    john->start();

    ASSERT_TRUE(QTest::qWaitFor([&]() { return !john->error().isEmpty(); }));
    EXPECT_TRUE(john->error().startsWith(QStringLiteral("CLAUDE_CODE_OAUTH_TOKEN is not set")));
    EXPECT_TRUE(reaches(john, QStringLiteral("stopped")));
}

TEST_F(GuildViewModelTest, SelectNeighbour_StopsAtTheEnds)
{
    GuildViewModel guild((Workspace(root)));

    guild.selectNeighbour(-1);
    EXPECT_EQ(guild.current()->name(), QStringLiteral("john"));
    guild.selectNeighbour(1);
    guild.selectNeighbour(1);
    EXPECT_EQ(guild.current()->name(), QStringLiteral("kate"));
}
