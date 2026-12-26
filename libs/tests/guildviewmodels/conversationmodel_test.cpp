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

    static LogEvent mail(const QString& sender, const QString& text, int second)
    {
        LogEvent started = event(LogEvent::Type::TurnStarted,
                                 QStringLiteral("[from: %1]\n\n%2").arg(sender, text), second);
        started.sender = sender;
        return started;
    }

    const ConversationModel* detailsOf(int row) const
    {
        return value(row, ConversationModel::DetailsRole).value<ConversationModel*>();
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
    model.append(event(LogEvent::Type::TurnStarted, QStringLiteral("hi")));
    model.append(event(LogEvent::Type::Text, QStringLiteral("hello")));

    EXPECT_EQ(bodies(), QStringList({ "hi", "hello" }));
    EXPECT_EQ(value(0, ConversationModel::AuthorRole).toString(), QStringLiteral("user"));
    EXPECT_EQ(value(1, ConversationModel::KindRole).toString(), QStringLiteral("message"));
    EXPECT_EQ(value(1, ConversationModel::AuthorRole).toString(), QStringLiteral("john"));
}

TEST_F(ConversationModelTest, TurnForAnotherAgent_IsOneRowWithoutItsContent)
{
    model.append(event(LogEvent::Type::TurnStarted, QStringLiteral("hi")));
    model.append(mail(QStringLiteral("kate"), QStringLiteral("review it"), 10));
    EXPECT_TRUE(model.isAside());
    model.append(event(LogEvent::Type::Tool, QStringLiteral("Bash git diff"), 11));
    model.append(event(LogEvent::Type::Text, QStringLiteral("looks good"), 12));
    model.append(event(LogEvent::Type::TurnFinished, QString(), 13));

    EXPECT_EQ(bodies(), QStringList({ "hi", "" }));
    EXPECT_EQ(value(1, ConversationModel::KindRole).toString(), QStringLiteral("aside"));
    EXPECT_EQ(value(1, ConversationModel::PeersRole).toStringList(), QStringList({ "kate" }));
    EXPECT_FALSE(value(1, ConversationModel::FailedRole).toBool());

    const ConversationModel* details = detailsOf(1);
    ASSERT_NE(details, nullptr);
    ASSERT_EQ(details->rowCount(), 3);
    EXPECT_EQ(details->data(details->index(0), ConversationModel::BodyRole).toString(),
              QStringLiteral("review it"));
    EXPECT_EQ(details->data(details->index(0), ConversationModel::AuthorRole).toString(),
              QStringLiteral("kate"));
    EXPECT_EQ(details->data(details->index(1), ConversationModel::StepsRole).toStringList(),
              QStringList({ "Bash git diff" }));
    EXPECT_EQ(details->data(details->index(2), ConversationModel::BodyRole).toString(),
              QStringLiteral("looks good"));
}

TEST_F(ConversationModelTest, NeighbouringTurnsForOtherAgents_ShareOneRow)
{
    model.append(mail(QStringLiteral("kate"), QStringLiteral("one"), 0));
    model.append(mail(QStringLiteral("adam"), QStringLiteral("two"), 1000));
    const LogEvent last = mail(QStringLiteral("kate"), QStringLiteral("three"), 2000);
    model.append(last);

    ASSERT_EQ(model.rowCount(), 1);
    EXPECT_EQ(value(0, ConversationModel::PeersRole).toStringList(),
              QStringList({ "kate", "adam" }));
    EXPECT_EQ(value(0, ConversationModel::TimeRole).toDateTime(), last.time);
    EXPECT_EQ(detailsOf(0)->rowCount(), 3);

    model.append(event(LogEvent::Type::TurnStarted, QStringLiteral("hi"), 2001));
    EXPECT_FALSE(model.isAside());
    model.append(event(LogEvent::Type::Text, QStringLiteral("hello"), 2002));
    model.append(mail(QStringLiteral("kate"), QStringLiteral("four"), 2003));
    EXPECT_EQ(bodies(), QStringList({ "", "hi", "hello", "" }));

    model.append(mail(QStringLiteral("kate"), QStringLiteral("five"), 86400));
    EXPECT_EQ(model.rowCount(), 5);
}

TEST_F(ConversationModelTest, FailedTurnForAnotherAgent_MarksItsRow)
{
    model.append(mail(QStringLiteral("kate"), QStringLiteral("review it"), 0));
    LogEvent finished = event(LogEvent::Type::TurnFinished, QStringLiteral("stopped"));
    finished.failed = true;
    model.append(finished);

    ASSERT_EQ(model.rowCount(), 1);
    EXPECT_TRUE(value(0, ConversationModel::FailedRole).toBool());
    EXPECT_EQ(detailsOf(0)->rowCount(), 2);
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
    model.setQueued({ { "1", "first", time }, { "2", "second", time } });
    model.append(event(LogEvent::Type::Text, QStringLiteral("busy")));

    EXPECT_EQ(bodies(), QStringList({ "busy", "first", "second" }));
    EXPECT_FALSE(value(0, ConversationModel::WaitingRole).toBool());
    EXPECT_TRUE(value(1, ConversationModel::WaitingRole).toBool());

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

TEST_F(ConversationModelTest, QueuedMail_StaysOutOfTheConversation)
{
    const QDateTime time = QDateTime::currentDateTime();
    model.setQueued({ { "1", "[from: kate]\n\nsecret", time }, { "2", "mine", time } });

    EXPECT_EQ(bodies(), QStringList({ "mine" }));
}
