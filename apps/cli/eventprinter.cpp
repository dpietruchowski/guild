#include "eventprinter.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>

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
            m_error << "→ " << block.value(QStringLiteral("name")).toString() << '\n' << Qt::flush;
        }
    }
}

void EventPrinter::printResult(const QJsonObject& message)
{
    const double seconds = message.value(QStringLiteral("duration_ms")).toDouble() / 1000.0;
    const int turns = message.value(QStringLiteral("num_turns")).toInt();
    const double cost = message.value(QStringLiteral("total_cost_usd")).toDouble();

    m_error << "· " << turns << " turns, " << QString::number(seconds, 'f', 1) << "s, $"
            << QString::number(cost, 'f', 4) << '\n'
            << Qt::flush;

    if (message.value(QStringLiteral("is_error")).toBool())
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
