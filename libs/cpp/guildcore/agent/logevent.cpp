#include "logevent.h"

#include <QJsonArray>
#include <QRegularExpression>

#include "claudecpp/process/toolsummary.h"
#include "signature.h"

static constexpr int TOOL_SUMMARY_LIMIT = 100;

double TurnUsage::contextPercent(qint64 contextTokens) const
{
    return contextWindow > 0 ? 100.0 * contextTokens / contextWindow : 0.0;
}

static QDateTime parseTime(const QJsonValue& value)
{
    return QDateTime::fromString(value.toString(), Qt::ISODateWithMs);
}

static qint64 promptTokens(const QJsonObject& usage)
{
    return usage.value(QStringLiteral("input_tokens")).toInteger()
        + usage.value(QStringLiteral("cache_creation_input_tokens")).toInteger()
        + usage.value(QStringLiteral("cache_read_input_tokens")).toInteger();
}

static QStringList receiversOf(const QJsonObject& tool)
{
    static const QRegularExpression send(
        QStringLiteral("(?:^|[;&|(\\n])\\s*guild\\s+send\\s+[\"']?([\\w-]+)"));

    const QString command = tool.value(QStringLiteral("input"))
                                .toObject()
                                .value(QStringLiteral("command"))
                                .toString();
    QStringList receivers;
    for (const QRegularExpressionMatch& match : send.globalMatch(command))
    {
        receivers.append(match.captured(1));
    }
    receivers.removeDuplicates();
    return receivers;
}

static QList<LogEvent> assistantEvents(const QJsonObject& message)
{
    const QJsonObject reply = message.value(QStringLiteral("message")).toObject();
    const QJsonArray content = reply.value(QStringLiteral("content")).toArray();
    const QDateTime time = parseTime(message.value(QStringLiteral("timestamp")));
    const bool fromSubagent
        = !message.value(QStringLiteral("parent_tool_use_id")).toString().isEmpty();
    const qint64 tokens = promptTokens(reply.value(QStringLiteral("usage")).toObject());

    QList<LogEvent> events;
    if (!fromSubagent && tokens > 0)
    {
        LogEvent event;
        event.type = LogEvent::Type::Context;
        event.time = time;
        event.contextTokens = tokens;
        events.append(event);
    }
    for (const QJsonValue& value : content)
    {
        const QJsonObject block = value.toObject();
        const QString type = block.value(QStringLiteral("type")).toString();

        LogEvent event;
        event.time = time;
        if (type == QStringLiteral("text"))
        {
            event.type = LogEvent::Type::Text;
            event.text = block.value(QStringLiteral("text")).toString();
            events.append(event);
        }
        else if (type == QStringLiteral("tool_use"))
        {
            event.type = LogEvent::Type::Tool;
            event.text = toolSummary(block, TOOL_SUMMARY_LIMIT);
            event.receivers = receiversOf(block);
            events.append(event);
        }
    }
    return events;
}

static qint64 contextWindow(const QJsonObject& message)
{
    const QJsonObject models = message.value(QStringLiteral("modelUsage")).toObject();

    qint64 window = 0;
    qint64 widest = -1;

    for (const QJsonValue& model : models)
    {
        const QJsonObject usage = model.toObject();
        const qint64 prompt = usage.value(QStringLiteral("inputTokens")).toInteger()
            + usage.value(QStringLiteral("cacheCreationInputTokens")).toInteger()
            + usage.value(QStringLiteral("cacheReadInputTokens")).toInteger();

        if (prompt > widest)
        {
            widest = prompt;
            window = usage.value(QStringLiteral("contextWindow")).toInteger();
        }
    }
    return window;
}

static LogEvent resultEvent(const QJsonObject& message)
{
    const QJsonObject usage = message.value(QStringLiteral("usage")).toObject();

    LogEvent event;
    event.type = LogEvent::Type::Result;
    event.failed = message.value(QStringLiteral("is_error")).toBool();
    event.usage.steps = message.value(QStringLiteral("num_turns")).toInt();
    event.usage.seconds = message.value(QStringLiteral("duration_ms")).toDouble() / 1000.0;
    event.usage.input = usage.value(QStringLiteral("input_tokens")).toInteger();
    event.usage.cacheWritten
        = usage.value(QStringLiteral("cache_creation_input_tokens")).toInteger();
    event.usage.cacheRead = usage.value(QStringLiteral("cache_read_input_tokens")).toInteger();
    event.usage.output = usage.value(QStringLiteral("output_tokens")).toInteger();
    event.usage.contextWindow = contextWindow(message);
    return event;
}

static QList<LogEvent> guildEvents(const QJsonObject& message)
{
    const QString name = message.value(QStringLiteral("event")).toString();

    LogEvent event;
    event.time = parseTime(message.value(QStringLiteral("time")));
    event.message = message.value(QStringLiteral("message")).toString();

    if (name == QStringLiteral("started"))
    {
        event.type = LogEvent::Type::TurnStarted;
        event.text = message.value(QStringLiteral("text")).toString();
        event.sender = message.value(QStringLiteral("from")).toString(messageSender(event.text));
        return { event };
    }
    if (name == QStringLiteral("finished"))
    {
        event.type = LogEvent::Type::TurnFinished;
        event.text = message.value(QStringLiteral("error")).toString();
        event.failed = message.value(QStringLiteral("exitCode")).toInt() != 0;
        return { event };
    }
    return {};
}

QList<LogEvent> logEvents(const QJsonObject& message)
{
    const QString type = message.value(QStringLiteral("type")).toString();
    if (type == QStringLiteral("assistant"))
    {
        return assistantEvents(message);
    }
    if (type == QStringLiteral("result"))
    {
        return { resultEvent(message) };
    }
    if (type == QStringLiteral("guild"))
    {
        return guildEvents(message);
    }
    return {};
}
