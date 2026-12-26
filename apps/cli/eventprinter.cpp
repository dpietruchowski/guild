#include "eventprinter.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>

#include <claudecpp/process/toolsummary.h>

static constexpr int TOOL_LINE_LIMIT = 100;

EventPrinter::EventPrinter(bool raw, QObject* parent)
    : QObject(parent)
    , m_out(stdout)
    , m_error(stderr)
    , m_raw(raw)
{
}

void EventPrinter::attach(Guild& guild)
{
    connect(&guild, &Guild::messageReceived, this, &EventPrinter::printMessage);
    connect(&guild, &Guild::invalidLineReceived, this,
            [this](const QString& line)
            {
                if (m_ignoreInvalidLines)
                {
                    return;
                }
                m_error << "? " << line << '\n' << Qt::flush;
            });
    connect(&guild, &Guild::finished, this,
            [this, &guild](int code)
            {
                if (code != 0)
                {
                    const QString reason = guild.standardError().trimmed();
                    if (!reason.isEmpty())
                    {
                        m_error << reason << '\n' << Qt::flush;
                    }
                }
                finish(code);
            });
    connect(&guild, &Guild::failed, this,
            [this](const QString& reason)
            {
                m_error << "guild: " << reason << '\n' << Qt::flush;
                finish(1);
            });
}

void EventPrinter::ignoreInvalidLines() { m_ignoreInvalidLines = true; }

void EventPrinter::replay() { m_replay = true; }

bool EventPrinter::isDone() const { return m_done; }

int EventPrinter::exitCode() const { return m_exitCode; }

void EventPrinter::printMessage(const QJsonObject& message)
{
    if (m_raw)
    {
        m_out << QString::fromUtf8(QJsonDocument(message).toJson(QJsonDocument::Compact)) << '\n'
              << Qt::flush;
        return;
    }

    const QString type = message.value(QStringLiteral("type")).toString();
    if (type == QStringLiteral("assistant"))
    {
        printAssistant(message);
    }
    else if (type == QStringLiteral("result"))
    {
        printResult(message);
    }
    else if (type == QStringLiteral("guild"))
    {
        printGuildEvent(message);
    }
}

void EventPrinter::printGuildEvent(const QJsonObject& message)
{
    const QString event = message.value(QStringLiteral("event")).toString();
    if (event == QStringLiteral("started") && m_replay)
    {
        const QDateTime time = QDateTime::fromString(
            message.value(QStringLiteral("time")).toString(), Qt::ISODateWithMs);
        m_out << "\n[" << time.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
              << "] > " << message.value(QStringLiteral("text")).toString() << '\n'
              << Qt::flush;
    }
    else if (event == QStringLiteral("finished")
             && message.value(QStringLiteral("exitCode")).toInt() != 0)
    {
        const QString reason = message.value(QStringLiteral("error")).toString();
        m_error << "guild: turn failed" << (reason.isEmpty() ? QString() : ": " + reason) << '\n'
                << Qt::flush;
    }
}

void EventPrinter::printAssistant(const QJsonObject& message)
{
    const QJsonArray content = message.value(QStringLiteral("message"))
                                   .toObject()
                                   .value(QStringLiteral("content"))
                                   .toArray();

    for (const QJsonValue& value : content)
    {
        const QJsonObject block = value.toObject();
        const QString type = block.value(QStringLiteral("type")).toString();

        if (type == QStringLiteral("text"))
        {
            m_out << block.value(QStringLiteral("text")).toString() << '\n' << Qt::flush;
        }
        else if (type == QStringLiteral("tool_use"))
        {
            m_error << "→ " << toolSummary(block, TOOL_LINE_LIMIT) << '\n' << Qt::flush;
        }
    }
}

static QString formatTokens(double tokens)
{
    if (tokens < 1000.0)
    {
        return QString::number(qRound(tokens));
    }
    if (tokens < 1000000.0)
    {
        return QString::number(tokens / 1000.0, 'f', 1) + QLatin1Char('k');
    }
    return QString::number(tokens / 1000000.0, 'f', 1) + QLatin1Char('M');
}

static double contextWindow(const QJsonObject& message)
{
    const QJsonObject models = message.value(QStringLiteral("modelUsage")).toObject();

    double window = 0.0;
    double widest = -1.0;

    for (auto model = models.begin(); model != models.end(); ++model)
    {
        const QJsonObject usage = model.value().toObject();
        const double prompt = usage.value(QStringLiteral("inputTokens")).toDouble()
            + usage.value(QStringLiteral("cacheCreationInputTokens")).toDouble()
            + usage.value(QStringLiteral("cacheReadInputTokens")).toDouble();

        if (prompt > widest)
        {
            widest = prompt;
            window = usage.value(QStringLiteral("contextWindow")).toDouble();
        }
    }

    return window;
}

void EventPrinter::printResult(const QJsonObject& message)
{
    const double seconds = message.value(QStringLiteral("duration_ms")).toDouble() / 1000.0;
    const int turns = message.value(QStringLiteral("num_turns")).toInt();
    const QJsonObject usage = message.value(QStringLiteral("usage")).toObject();

    const double input = usage.value(QStringLiteral("input_tokens")).toDouble();
    const double written = usage.value(QStringLiteral("cache_creation_input_tokens")).toDouble();
    const double read = usage.value(QStringLiteral("cache_read_input_tokens")).toDouble();
    const double output = usage.value(QStringLiteral("output_tokens")).toDouble();
    const double prompt = input + written + read;
    const double window = contextWindow(message);

    m_error << "· " << turns << " turns, " << QString::number(seconds, 'f', 1) << "s, ctx "
            << formatTokens(prompt);

    if (window > 0.0)
    {
        m_error << '/' << formatTokens(window) << " ("
                << QString::number(100.0 * prompt / window, 'f', 1) << "%)";
    }

    m_error << '\n'
            << "· in " << qRound(input) << ", cache " << qRound(written) << " new + "
            << qRound(read) << " read, out " << qRound(output) << '\n'
            << Qt::flush;

    if (!m_replay && message.value(QStringLiteral("is_error")).toBool())
    {
        m_exitCode = 1;
    }
}

void EventPrinter::finish(int code)
{
    if (m_done)
    {
        return;
    }

    m_done = true;
    if (code != 0)
    {
        m_exitCode = code;
    }
    QCoreApplication::exit(m_exitCode);
}
