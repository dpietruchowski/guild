#include <QAbstractItemModelTester>
#include <gtest/gtest.h>

#include "guildviewmodels/conversationmodel.h"
#include "qtprinters.h"

class ConversationModelTest : public ::testing::Test
{
protected:
    static LogEvent event(LogEvent::Type type, const QString& text, int second = 0)
    {
        LogEvent event;
        event.type = type;
        event.text = text;
        event.sender = QStringLiteral("user");
        event.time = QDateTime(QDate(2026, 1, 2), QTime(12, 0)).addSecs(second);
        return event;
    }

    QVariant value(int row, ConversationModel::Role role) const
    {
        return model.data(model.index(row), role);
    }

    QStringList bodies() const
    {
        QStringList result;
        for (int row = 0; row < model.rowCount(); ++row)
        {
            result.append(value(row, ConversationModel::BodyRole).toString());
        }
        return result;
    }

    ConversationModel model { QStringLiteral("john") };
    QAbstractItemModelTester tester { &model,
                                      QAbstractItemModelTester::FailureReportingMode::Fatal };
};

TEST_F(ConversationModelTest, Turn_ShowsWhoSaidWhat)
{
    LogEvent started = event(LogEvent::Type::TurnStarted, QStringLiteral("[from: kate]\n\nhi"));
    started.sender = QStringLiteral("kate");
    model.append(started);
    model.append(event(LogEvent::Type::Text, QStringLiteral("hello")));

    EXPECT_EQ(bodies(), QStringList({ "hi", "hello" }));
    EXPECT_EQ(value(0, ConversationModel::KindRole).toString(), QStringLiteral("mail"));
    EXPECT_EQ(value(0, ConversationModel::PeerRole).toString(), QStringLiteral("kate"));
    EXPECT_EQ(value(0, ConversationModel::AuthorRole).toString(), QStringLiteral("kate"));
    EXPECT_EQ(value(1, ConversationModel::KindRole).toString(), QStringLiteral("message"));
    EXPECT_EQ(value(1, ConversationModel::AuthorRole).toString(), QStringLiteral("john"));
}

TEST_F(ConversationModelTest, SentMail_StandsWhereItWasSentAndOnlyOnce)
{
    const LogEvent asked = event(LogEvent::Type::TurnStarted, QStringLiteral("ask kate"));
    model.append(asked);
    model.append(event(LogEvent::Type::Text, QStringLiteral("asked"), 20));

    const QueuedMessage mail { "1", "[from: john]\n\nhow is it?", asked.time.addSecs(10) };
    model.addSentMail(QStringLiteral("kate"), mail);
    model.addSentMail(QStringLiteral("kate"), mail);

    EXPECT_EQ(bodies(), QStringList({ "ask kate", "how is it?", "asked" }));
    EXPECT_EQ(value(1, ConversationModel::KindRole).toString(), QStringLiteral("mail"));
    EXPECT_EQ(value(1, ConversationModel::AuthorRole).toString(), QStringLiteral("john"));
    EXPECT_EQ(value(1, ConversationModel::PeerRole).toString(), QStringLiteral("kate"));
}

TEST_F(ConversationModelTest, SentMail_StandsBeforeWaitingMessages)
{
    const QDateTime time = QDateTime::currentDateTime();
    model.setQueued({ { "2", "later", time } });
    model.addSentMail(QStringLiteral("kate"), { "1", "now", time.addSecs(10) });

    EXPECT_EQ(bodies(), QStringList({ "now", "later" }));
    EXPECT_FALSE(value(0, ConversationModel::WaitingRole).toBool());
    EXPECT_TRUE(value(1, ConversationModel::WaitingRole).toBool());
}

TEST_F(ConversationModelTest, NeighbouringSteps_ShareOneRow)
{
    model.append(event(LogEvent::Type::Tool, QStringLiteral("Bash ls")));
    model.append(event(LogEvent::Type::Tool, QStringLiteral("Read a.h")));
    model.append(event(LogEvent::Type::Text, QStringLiteral("done")));
    model.append(event(LogEvent::Type::Tool, QStringLiteral("Bash pwd")));

    ASSERT_EQ(model.rowCount(), 3);
    EXPECT_EQ(value(0, ConversationModel::StepsRole).toStringList(),
              QStringList({ "Bash ls", "Read a.h" }));
    EXPECT_EQ(value(2, ConversationModel::StepsRole).toStringList(), QStringList({ "Bash pwd" }));
}

TEST_F(ConversationModelTest, Groups_BreakOnAuthorAndOnTime)
{
    model.append(event(LogEvent::Type::TurnStarted, QStringLiteral("hi")));
    model.append(event(LogEvent::Type::Text, QStringLiteral("one"), 1));
    model.append(event(LogEvent::Type::Text, QStringLiteral("two"), 2));
    model.append(event(LogEvent::Type::Text, QStringLiteral("three"), 400));

    EXPECT_TRUE(value(0, ConversationModel::StartsGroupRole).toBool());
    EXPECT_TRUE(value(1, ConversationModel::StartsGroupRole).toBool());
    EXPECT_FALSE(value(2, ConversationModel::StartsGroupRole).toBool());
    EXPECT_TRUE(value(3, ConversationModel::StartsGroupRole).toBool());
}

TEST_F(ConversationModelTest, Days_AreSeparated)
{
    model.append(event(LogEvent::Type::Text, QStringLiteral("one")));
    model.append(event(LogEvent::Type::Text, QStringLiteral("two"), 1));
    model.append(event(LogEvent::Type::Text, QStringLiteral("three"), 86400));

    EXPECT_TRUE(value(0, ConversationModel::StartsDayRole).toBool());
    EXPECT_FALSE(value(1, ConversationModel::StartsDayRole).toBool());
    EXPECT_TRUE(value(2, ConversationModel::StartsDayRole).toBool());
}

TEST_F(ConversationModelTest, FailedTurn_IsShown)
{
    LogEvent finished = event(LogEvent::Type::TurnFinished, QStringLiteral("stopped"));
    model.append(finished);
    EXPECT_EQ(model.rowCount(), 0);

    finished.failed = true;
    model.append(finished);
    ASSERT_EQ(model.rowCount(), 1);
    EXPECT_EQ(value(0, ConversationModel::KindRole).toString(), QStringLiteral("failure"));
}

TEST_F(ConversationModelTest, QueuedMessages_WaitAtTheEndUntilTheirTurn)
{
    const QDateTime time = QDateTime::currentDateTime();
    model.setQueued({ { "1", "first", time }, { "2", "[from: kate]\n\nsecond", time } });
    model.append(event(LogEvent::Type::Text, QStringLiteral("busy")));

    EXPECT_EQ(bodies(), QStringList({ "busy", "first", "second" }));
    EXPECT_FALSE(value(0, ConversationModel::WaitingRole).toBool());
    EXPECT_TRUE(value(1, ConversationModel::WaitingRole).toBool());
    EXPECT_EQ(value(2, ConversationModel::AuthorRole).toString(), QStringLiteral("kate"));

    LogEvent started = event(LogEvent::Type::TurnStarted, QStringLiteral("first"));
    started.message = QStringLiteral("1");
    model.append(started);

    EXPECT_EQ(bodies(), QStringList({ "busy", "first", "second" }));
    EXPECT_FALSE(value(1, ConversationModel::WaitingRole).toBool());
    EXPECT_TRUE(value(2, ConversationModel::WaitingRole).toBool());
}

TEST_F(ConversationModelTest, Queue_FollowsTheDisk)
{
    const QDateTime time = QDateTime::currentDateTime();
    model.setQueued({ { "1", "a", time }, { "3", "c", time } });
    model.setQueued({ { "2", "b", time }, { "3", "c", time }, { "4", "d", time } });

    EXPECT_EQ(bodies(), QStringList({ "b", "c", "d" }));
}
