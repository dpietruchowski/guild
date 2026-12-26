#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <gtest/gtest.h>

#include "guildcore/agent/logfollower.h"
#include "guildcore/agent/mailbox.h"
#include "qtprinters.h"

class MailboxTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        const QString name
            = QString::fromLatin1(::testing::UnitTest::GetInstance()->current_test_info()->name());
        root = QDir(QStringLiteral(GUILD_TEST_SCRATCH_DIR))
                   .filePath(QStringLiteral("mailbox-") + name);
        QDir(root).removeRecursively();
        QDir().mkpath(root);
    }

    void TearDown() override { QDir(root).removeRecursively(); }

    void writeLog(const QByteArray& data, QIODevice::OpenMode mode = QIODevice::Append)
    {
        QFile file(Mailbox(root).logFile());
        file.open(QIODevice::WriteOnly | mode);
        file.write(data);
    }

    QString root;
};

TEST_F(MailboxTest, Enqueue_LeavesOneFileWithTheText)
{
    const Mailbox mailbox(root);

    const QString id = mailbox.enqueue(QStringLiteral("zażółć"));

    QFile file(root + QStringLiteral("/inbox/") + id);
    ASSERT_TRUE(file.open(QIODevice::ReadOnly));
    EXPECT_EQ(QString::fromUtf8(file.readAll()), QStringLiteral("zażółć"));
    EXPECT_EQ(mailbox.queuedCount(), 1);
}

TEST_F(MailboxTest, Enqueue_NeedsNothingButTheInbox)
{
    ASSERT_FALSE(Mailbox(root).enqueue(QStringLiteral("hello")).isEmpty());

    EXPECT_EQ(QDir(root).entryList(QDir::AllEntries | QDir::NoDotAndDotDot),
              QStringList({ "inbox" }));
}

TEST_F(MailboxTest, Enqueue_WithoutAccess_ReturnsNothing)
{
    QFile blocker(root + QStringLiteral("/inbox"));
    ASSERT_TRUE(blocker.open(QIODevice::WriteOnly));

    EXPECT_TRUE(Mailbox(root).enqueue(QStringLiteral("hello")).isEmpty());
}

TEST_F(MailboxTest, HalfWrittenMessages_AreNotCounted)
{
    const Mailbox mailbox(root);
    ASSERT_TRUE(mailbox.prepare());
    QFile draft(root + QStringLiteral("/inbox/.draft"));
    ASSERT_TRUE(draft.open(QIODevice::WriteOnly));

    EXPECT_EQ(mailbox.queuedCount(), 0);
}

TEST_F(MailboxTest, Follower_WaitsForTheRestOfALine)
{
    LogFollower follower;
    QSignalSpy messages(&follower, &LogFollower::messageReceived);
    follower.open(Mailbox(root).logFile());

    follower.read();
    writeLog("{\"type\":\"assis");
    follower.read();
    EXPECT_EQ(messages.count(), 0);

    writeLog("tant\"}\n");
    follower.read();
    ASSERT_EQ(messages.count(), 1);
    EXPECT_EQ(messages.at(0).at(0).toJsonObject().value("type").toString(),
              QStringLiteral("assistant"));
}

TEST_F(MailboxTest, Follower_StartsOverWhenTheLogIsReplaced)
{
    LogFollower follower;
    QSignalSpy messages(&follower, &LogFollower::messageReceived);
    writeLog("{\"index\":1}\n{\"index\":2}\n");
    follower.open(Mailbox(root).logFile());
    follower.read();

    writeLog("{\"index\":3}\n", QIODevice::Truncate);
    follower.read();

    ASSERT_EQ(messages.count(), 3);
    EXPECT_EQ(messages.at(2).at(0).toJsonObject().value("index").toInt(), 3);
}

TEST_F(MailboxTest, Follower_StoppedByAListener_DeliversNothingMore)
{
    LogFollower follower;
    QSignalSpy messages(&follower, &LogFollower::messageReceived);
    QObject::connect(&follower, &LogFollower::messageReceived, &follower, &LogFollower::stop);
    writeLog("{\"index\":1}\n{\"index\":2}\n");
    follower.open(Mailbox(root).logFile());

    follower.read();

    EXPECT_EQ(messages.count(), 1);
}
