#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QSignalSpy>
#include <QTest>
#include <functional>
#include <gtest/gtest.h>

#include "guildcore/agent/worker.h"
#include "qtprinters.h"

static const QString SESSION = QStringLiteral("session-1");

static const QString FAKE_CLAUDE = QStringLiteral(R"sh(
sessions=$0
option=$1
session=$2
mkdir -p "$sessions"
touch "$sessions/$session.jsonl"
printf '{"type":"spawn","value":"%s %s"}\n' "$option" "$session"
while IFS= read -r line; do
    uuid=$(printf '%s' "$line" | sed 's/.*"uuid":"\([^"]*\)".*/\1/')
    text=$(printf '%s' "$line" | sed 's/.*"content":"\([^"]*\)".*/\1/')
    result() { printf '{"type":"result","is_error":%s,"result":"%s","user_message_uuid":"%s"}\n' "$1" "$2" "$uuid"; }
    case "$text" in
        bad) result true "boom" ;;
        die) echo "fatal" >&2; exit 3 ;;
        quit) exit 0 ;;
        hang) echo '{"type":"hanging"}'; exec sleep 30 ;;
        /clear)
            session=session-2
            touch "$sessions/$session.jsonl"
            printf '{"type":"system","subtype":"init","session_id":"%s"}\n' "$session"
            result false "" ;;
        woken)
            echo '{"type":"result","is_error":true,"result":"not yours"}'
            sleep 0.3
            result false "yours" ;;
        last) result false "last"; exit 0 ;;
        *) echo plain; result false "$text" ;;
    esac
done
)sh");

class WorkerTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        const QString name
            = QString::fromLatin1(::testing::UnitTest::GetInstance()->current_test_info()->name());
        root = QDir(QStringLiteral(GUILD_TEST_SCRATCH_DIR))
                   .filePath(QStringLiteral("worker-") + name);
        QDir(root).removeRecursively();
        QDir().mkpath(root);
        ASSERT_TRUE(mailbox().prepare());
    }

    void TearDown() override { QDir(root).removeRecursively(); }

    Mailbox mailbox() const { return Mailbox(root); }

    QString sessionsPath() const { return root + QStringLiteral("/sessions"); }

    std::unique_ptr<Worker> makeWorker() const
    {
        return std::make_unique<Worker>(
            mailbox(), sessionsPath(), SESSION, QStringLiteral("sh"),
            QStringList { QStringLiteral("-c"), FAKE_CLAUDE, sessionsPath() });
    }

    void stop(Worker& worker) const
    {
        QSignalSpy stopped(&worker, &Worker::stopped);
        worker.stop();
        ASSERT_TRUE(stopped.count() == 1 || stopped.wait());
    }

    void queue(const QString& id, const QByteArray& text) const
    {
        write(root + QStringLiteral("/inbox/") + id, text);
    }

    void write(const QString& path, const QByteArray& data) const
    {
        QFile file(path);
        ASSERT_TRUE(file.open(QIODevice::WriteOnly));
        file.write(data);
    }

    QList<QByteArray> logLines() const
    {
        QFile file(mailbox().logFile());
        if (!file.open(QIODevice::ReadOnly))
        {
            return {};
        }
        QList<QByteArray> lines = file.readAll().split('\n');
        lines.removeAll(QByteArray());
        return lines;
    }

    QList<QJsonObject> logged(const std::function<bool(const QJsonObject&)>& matches) const
    {
        QList<QJsonObject> found;
        for (const QByteArray& line : logLines())
        {
            const QJsonObject object = QJsonDocument::fromJson(line).object();
            if (matches(object))
            {
                found.append(object);
            }
        }
        return found;
    }

    QList<QJsonObject> withType(const QString& type) const
    {
        return logged([&type](const QJsonObject& object)
                      { return object.value(QStringLiteral("type")).toString() == type; });
    }

    QList<QJsonObject> finishedTurns() const
    {
        return logged(
            [](const QJsonObject& object) {
                return object.value(QStringLiteral("event")).toString()
                    == QStringLiteral("finished");
            });
    }

    QStringList spawns() const
    {
        QStringList values;
        for (const QJsonObject& spawn : withType(QStringLiteral("spawn")))
        {
            values.append(spawn.value(QStringLiteral("value")).toString());
        }
        return values;
    }

    bool waitForFinishedTurns(int count) const
    {
        return QTest::qWaitFor([this, count]()
                               { return finishedTurns().size() >= count && idle(); }, 5000);
    }

    bool idle() const { return mailbox().currentMessage().isEmpty(); }

    QString root;
};

TEST_F(WorkerTest, Messages_ShareOneProcessOldestFirst)
{
    queue(QStringLiteral("2"), "second");
    queue(QStringLiteral("1"), "first");
    const auto worker = makeWorker();

    ASSERT_TRUE(worker->start());
    ASSERT_TRUE(waitForFinishedTurns(2));

    QStringList order;
    for (const QJsonObject& object : logged([](const QJsonObject&) { return true; }))
    {
        const QString type = object.value(QStringLiteral("type")).toString();
        if (type == QStringLiteral("guild"))
        {
            order.append(object.value(QStringLiteral("event")).toString()
                         + object.value(QStringLiteral("message")).toString());
        }
        else if (type == QStringLiteral("result"))
        {
            order.append(object.value(QStringLiteral("result")).toString());
        }
    }
    EXPECT_EQ(order,
              QStringList({ "started1", "first", "finished1", "started2", "second", "finished2" }));
    EXPECT_EQ(spawns(), QStringList({ "--session-id session-1" }));
    EXPECT_TRUE(logLines().contains("plain"));
    EXPECT_EQ(mailbox().queuedCount(), 0);
}

TEST_F(WorkerTest, Claude_IsNotStartedBeforeTheFirstMessage)
{
    const auto worker = makeWorker();

    ASSERT_TRUE(worker->start());
    QTest::qWait(500);

    EXPECT_TRUE(logLines().isEmpty());
}

TEST_F(WorkerTest, StartedEvent_NamesTheSender)
{
    queue(QStringLiteral("1"), "[from: kate]\n\nhello");
    queue(QStringLiteral("2"), "hello");
    const auto worker = makeWorker();

    ASSERT_TRUE(worker->start());
    ASSERT_TRUE(waitForFinishedTurns(2));

    const QList<QJsonObject> started = logged(
        [](const QJsonObject& object)
        { return object.value(QStringLiteral("event")).toString() == QStringLiteral("started"); });
    EXPECT_EQ(started.at(0).value("from").toString(), QStringLiteral("kate"));
    EXPECT_EQ(started.at(1).value("from").toString(), QStringLiteral("user"));
}

TEST_F(WorkerTest, FailedTurn_IsReportedAndTheProcessStays)
{
    queue(QStringLiteral("1"), "bad");
    queue(QStringLiteral("2"), "good");
    const auto worker = makeWorker();

    ASSERT_TRUE(worker->start());
    ASSERT_TRUE(waitForFinishedTurns(2));

    const QList<QJsonObject> turns = finishedTurns();
    EXPECT_EQ(turns.at(0).value("exitCode").toInt(), 1);
    EXPECT_EQ(turns.at(0).value("error").toString(), QStringLiteral("boom"));
    EXPECT_EQ(turns.at(1).value("exitCode").toInt(-1), 0);
    EXPECT_FALSE(turns.at(1).contains("error"));
    EXPECT_EQ(spawns().size(), 1);
}

TEST_F(WorkerTest, ResultOfAnotherTurn_DoesNotFinishTheMessage)
{
    queue(QStringLiteral("1"), "woken");
    const auto worker = makeWorker();

    ASSERT_TRUE(worker->start());
    ASSERT_TRUE(waitForFinishedTurns(1));

    EXPECT_EQ(finishedTurns().at(0).value("exitCode").toInt(-1), 0);
    EXPECT_EQ(withType(QStringLiteral("result")).size(), 2);
}

TEST_F(WorkerTest, DeathDuringATurn_IsReportedAndTheNextMessageResumes)
{
    queue(QStringLiteral("1"), "die");
    queue(QStringLiteral("2"), "quit");
    queue(QStringLiteral("3"), "good");
    const auto worker = makeWorker();

    ASSERT_TRUE(worker->start());
    ASSERT_TRUE(waitForFinishedTurns(3));

    const QList<QJsonObject> turns = finishedTurns();
    EXPECT_EQ(turns.at(0).value("exitCode").toInt(), 3);
    EXPECT_TRUE(turns.at(0).value("error").toString().contains("fatal"));
    EXPECT_EQ(turns.at(1).value("exitCode").toInt(), 1);
    EXPECT_EQ(turns.at(2).value("exitCode").toInt(-1), 0);
    EXPECT_EQ(
        spawns(),
        QStringList({ "--session-id session-1", "--resume session-1", "--resume session-1" }));
}

TEST_F(WorkerTest, DeathWhileIdle_IsNoticedByTheNextMessage)
{
    queue(QStringLiteral("1"), "last");
    const auto worker = makeWorker();
    ASSERT_TRUE(worker->start());
    ASSERT_TRUE(waitForFinishedTurns(1));
    QTest::qWait(300);

    queue(QStringLiteral("2"), "good");
    ASSERT_TRUE(waitForFinishedTurns(2));

    EXPECT_EQ(finishedTurns().at(1).value("exitCode").toInt(-1), 0);
    EXPECT_EQ(spawns().size(), 2);
}

TEST_F(WorkerTest, ClearedSession_SurvivesARestart)
{
    queue(QStringLiteral("1"), "/clear");
    auto worker = makeWorker();
    ASSERT_TRUE(worker->start());
    ASSERT_TRUE(waitForFinishedTurns(1));
    stop(*worker);

    queue(QStringLiteral("2"), "good");
    worker = makeWorker();
    ASSERT_TRUE(worker->start());
    ASSERT_TRUE(waitForFinishedTurns(2));

    EXPECT_EQ(spawns(), QStringList({ "--session-id session-1", "--resume session-2" }));
}

TEST_F(WorkerTest, MissingProgram_IsReportedAsNotStarted)
{
    Worker worker(mailbox(), sessionsPath(), SESSION, QStringLiteral("guild-no-such-binary"), {});
    queue(QStringLiteral("1"), "one");
    queue(QStringLiteral("2"), "two");

    ASSERT_TRUE(worker.start());
    ASSERT_TRUE(waitForFinishedTurns(2));

    EXPECT_EQ(finishedTurns().size(), 2);
    EXPECT_EQ(finishedTurns().at(0).value("exitCode").toInt(), 127);
    EXPECT_FALSE(finishedTurns().at(0).value("error").toString().isEmpty());
}

TEST_F(WorkerTest, HalfWrittenMessage_IsLeftAlone)
{
    queue(QStringLiteral(".draft"), "half");
    const auto worker = makeWorker();

    ASSERT_TRUE(worker->start());
    QTest::qWait(500);

    EXPECT_TRUE(logLines().isEmpty());
    EXPECT_TRUE(QFile::exists(root + QStringLiteral("/inbox/.draft")));
}

TEST_F(WorkerTest, TurnInterruptedByACrash_IsReportedAndNotRepeated)
{
    write(root + QStringLiteral("/working/1"), "lost");
    write(mailbox().logFile(), "{\"type\":\"assis");
    queue(QStringLiteral("2"), "next");
    const auto worker = makeWorker();

    ASSERT_TRUE(worker->start());
    ASSERT_TRUE(waitForFinishedTurns(2));

    const QList<QJsonObject> turns = finishedTurns();
    EXPECT_EQ(turns.at(0).value("message").toString(), QStringLiteral("1"));
    EXPECT_EQ(turns.at(0).value("exitCode").toInt(), 1);
    EXPECT_TRUE(turns.at(0).value("error").toString().startsWith("interrupted"));
    EXPECT_EQ(turns.at(1).value("message").toString(), QStringLiteral("2"));
    EXPECT_EQ(withType(QStringLiteral("result")).size(), 1);
    EXPECT_EQ(logLines().first(), QByteArray("{\"type\":\"assis"));
}

TEST_F(WorkerTest, Stop_InterruptsTheTurnAndKeepsTheQueue)
{
    queue(QStringLiteral("1"), "hang");
    queue(QStringLiteral("2"), "later");
    const auto worker = makeWorker();
    ASSERT_TRUE(worker->start());
    ASSERT_TRUE(
        QTest::qWaitFor([this]() { return !withType(QStringLiteral("hanging")).isEmpty(); }));

    stop(*worker);
    QTest::qWait(500);

    ASSERT_EQ(finishedTurns().size(), 1);
    EXPECT_EQ(finishedTurns().at(0).value("exitCode").toInt(), 143);
    EXPECT_TRUE(idle());
    EXPECT_EQ(mailbox().queuedCount(), 1);
}

TEST_F(WorkerTest, Stop_WhenIdle_EndsTheProcessWithoutReportingATurn)
{
    queue(QStringLiteral("1"), "good");
    const auto worker = makeWorker();
    ASSERT_TRUE(worker->start());
    ASSERT_TRUE(waitForFinishedTurns(1));

    stop(*worker);

    EXPECT_EQ(finishedTurns().size(), 1);
}

TEST_F(WorkerTest, Stop_BeforeAnyMessage_StopsAtOnce)
{
    const auto worker = makeWorker();
    QSignalSpy stopped(worker.get(), &Worker::stopped);
    ASSERT_TRUE(worker->start());

    worker->stop();

    EXPECT_EQ(stopped.count(), 1);
}
