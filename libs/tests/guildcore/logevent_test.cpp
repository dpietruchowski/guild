#include <QJsonDocument>
#include <gtest/gtest.h>

#include "guildcore/agent/logevent.h"
#include "qtprinters.h"

static QList<LogEvent> eventsOf(const QByteArray& line)
{
    return logEvents(QJsonDocument::fromJson(line).object());
}

TEST(LogEventTest, Assistant_SplitsIntoTextAndTools)
{
    const QList<LogEvent> events = eventsOf(
        R"({"type":"assistant","message":{"content":[{"type":"thinking","thinking":"hmm"},)"
        R"({"type":"text","text":"hello"},)"
        R"({"type":"tool_use","name":"Bash","input":{"command":"ls -la"}}]}})");

    ASSERT_EQ(events.size(), 2);
    EXPECT_EQ(events.at(0).type, LogEvent::Type::Text);
    EXPECT_EQ(events.at(0).text, QStringLiteral("hello"));
    EXPECT_EQ(events.at(1).type, LogEvent::Type::Tool);
    EXPECT_TRUE(events.at(1).text.contains(QStringLiteral("ls -la")));
}

TEST(LogEventTest, Tool_KnowsWhoGetsTheMail)
{
    const auto receivers = [](const QByteArray& command)
    {
        return eventsOf(R"({"type":"assistant","message":{"content":[{"type":"tool_use",)"
                        R"("name":"Bash","input":{"command":")"
                        + command + R"("}}]}})")
            .value(0)
            .receivers;
    };

    EXPECT_EQ(receivers(R"(guild send kate \"hi\")"), QStringList({ "kate" }));
    EXPECT_EQ(receivers(R"(cd x && guild send kate hi\nguild send adam hi; guild send kate yo)"),
              QStringList({ "kate", "adam" }));
    EXPECT_TRUE(receivers(R"(grep -rn \"guild send\" docker)").isEmpty());
    EXPECT_TRUE(receivers("guild list").isEmpty());
}

TEST(LogEventTest, Assistant_MeasuresTheContextOfItsOwnCall)
{
    const QList<LogEvent> events
        = eventsOf(R"({"type":"assistant","timestamp":"2026-01-02T03:04:05.006Z",)"
                   R"("message":{"usage":{"input_tokens":10,"cache_creation_input_tokens":90,)"
                   R"("cache_read_input_tokens":900},"content":[{"type":"text","text":"hi"}]}})");

    ASSERT_EQ(events.size(), 2);
    EXPECT_EQ(events.at(0).type, LogEvent::Type::Context);
    EXPECT_EQ(events.at(0).contextTokens, 1000);
    EXPECT_EQ(events.at(1).time.toUTC().time(), QTime(3, 4, 5, 6));
}

TEST(LogEventTest, Subagent_DoesNotMeasureTheContextOfTheAgent)
{
    const QList<LogEvent> events
        = eventsOf(R"({"type":"assistant","parent_tool_use_id":"toolu_1",)"
                   R"("message":{"usage":{"input_tokens":10},"content":[]}})");

    EXPECT_TRUE(events.isEmpty());
}

TEST(LogEventTest, Started_NamesTheSenderAndTheTime)
{
    const QList<LogEvent> events
        = eventsOf(R"({"type":"guild","event":"started","message":"1","from":"kate",)"
                   R"("text":"[from: kate]\n\nhi","time":"2026-01-02T03:04:05.006Z"})");

    ASSERT_EQ(events.size(), 1);
    EXPECT_EQ(events.at(0).type, LogEvent::Type::TurnStarted);
    EXPECT_EQ(events.at(0).message, QStringLiteral("1"));
    EXPECT_EQ(events.at(0).sender, QStringLiteral("kate"));
    EXPECT_EQ(events.at(0).text, QStringLiteral("[from: kate]\n\nhi"));
    EXPECT_EQ(events.at(0).time.toUTC().time(), QTime(3, 4, 5, 6));
}

TEST(LogEventTest, Started_FromAnOlderLog_TakesTheSenderFromTheText)
{
    const QList<LogEvent> signedTurn
        = eventsOf(R"({"type":"guild","event":"started","text":"[from: kate]\n\nhi"})");
    const QList<LogEvent> plainTurn = eventsOf(R"({"type":"guild","event":"started","text":"hi"})");

    ASSERT_EQ(signedTurn.size(), 1);
    ASSERT_EQ(plainTurn.size(), 1);
    EXPECT_EQ(signedTurn.at(0).sender, QStringLiteral("kate"));
    EXPECT_EQ(plainTurn.at(0).sender, QStringLiteral("user"));
}

TEST(LogEventTest, Finished_FailsOnANonZeroExitCode)
{
    const QList<LogEvent> good = eventsOf(R"({"type":"guild","event":"finished","exitCode":0})");
    const QList<LogEvent> bad
        = eventsOf(R"({"type":"guild","event":"finished","exitCode":143,"error":"stopped"})");

    ASSERT_EQ(good.size(), 1);
    ASSERT_EQ(bad.size(), 1);
    EXPECT_EQ(good.at(0).type, LogEvent::Type::TurnFinished);
    EXPECT_FALSE(good.at(0).failed);
    EXPECT_TRUE(bad.at(0).failed);
    EXPECT_EQ(bad.at(0).text, QStringLiteral("stopped"));
}

TEST(LogEventTest, Result_TakesTheWindowOfTheMainModel)
{
    const QList<LogEvent> events = eventsOf(
        R"({"type":"result","num_turns":3,"duration_ms":1500,"is_error":true,)"
        R"("usage":{"input_tokens":10,"cache_creation_input_tokens":90,)"
        R"("cache_read_input_tokens":49900,"output_tokens":7},)"
        R"("modelUsage":{"small":{"inputTokens":5,"contextWindow":1000},)"
        R"("main":{"inputTokens":10,"cacheReadInputTokens":49900,"contextWindow":200000}}})");

    ASSERT_EQ(events.size(), 1);
    const LogEvent& event = events.at(0);
    EXPECT_EQ(event.type, LogEvent::Type::Result);
    EXPECT_TRUE(event.failed);
    EXPECT_EQ(event.usage.steps, 3);
    EXPECT_DOUBLE_EQ(event.usage.seconds, 1.5);
    EXPECT_EQ(event.usage.output, 7);
    EXPECT_EQ(event.usage.contextWindow, 200000);
    EXPECT_DOUBLE_EQ(event.usage.contextPercent(50000), 25.0);
}

TEST(LogEventTest, Result_WithoutAWindow_HasNoPercentage)
{
    const QList<LogEvent> events = eventsOf(R"({"type":"result","usage":{"input_tokens":10}})");

    ASSERT_EQ(events.size(), 1);
    EXPECT_DOUBLE_EQ(events.at(0).usage.contextPercent(10), 0.0);
}

TEST(LogEventTest, OtherMessages_AreSkipped)
{
    EXPECT_TRUE(eventsOf(R"({"type":"system","subtype":"init"})").isEmpty());
    EXPECT_TRUE(eventsOf(R"({"type":"user","message":{"content":"x"}})").isEmpty());
    EXPECT_TRUE(eventsOf(R"({"type":"guild","event":"unheard-of"})").isEmpty());
}
