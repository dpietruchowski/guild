#include "eventprinter.h"

#include <QCoreApplication>
#include <QJsonDocument>

EventPrinter::EventPrinter(bool raw, QObject* parent)
    : QObject(parent)
    , m_out(stdout)
    , m_error(stderr)
    , m_raw(raw)
{
}

void EventPrinter::attach(Operation& operation)
{
    connect(&operation, &Operation::messageReceived, this, &EventPrinter::printMessage);
    connect(&operation, &Operation::invalidLineReceived, this,
            [this](const QString& line) { m_error << "? " << line << '\n'
                                                  << Qt::flush; });
    connect(&operation, &Operation::finished, this,
            [this](int code, const QString& error)
            {
                const QString reason = error.trimmed();
                if (code != 0 && !reason.isEmpty())
                {
                    m_error << reason << '\n' << Qt::flush;
                }
                finish(code);
            });
    connect(&operation, &Operation::failed, this,
            [this](const QString& reason)
            {
                m_error << "guild: " << reason << '\n' << Qt::flush;
                finish(1);
            });
}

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

    for (const LogEvent& event : logEvents(message))
    {
        printEvent(event);
    }
}

void EventPrinter::printEvent(const LogEvent& event)
{
    switch (event.type)
    {
        case LogEvent::Type::TurnStarted:
            if (m_replay)
            {
                m_out << "\n["
                      << event.time.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
                      << "] > " << event.text << '\n'
                      << Qt::flush;
            }
            break;
        case LogEvent::Type::Context:
            m_contextTokens = event.contextTokens;
            break;
        case LogEvent::Type::Text:
            m_out << event.text << '\n' << Qt::flush;
            break;
        case LogEvent::Type::Tool:
            m_error << "→ " << event.text << '\n' << Qt::flush;
            break;
        case LogEvent::Type::Result:
            printUsage(event.usage);
            m_contextTokens = 0;
            if (!m_replay && event.failed)
            {
                m_exitCode = 1;
            }
            break;
        case LogEvent::Type::TurnFinished:
            if (event.failed)
            {
                m_error << "guild: turn failed"
                        << (event.text.isEmpty() ? QString() : ": " + event.text) << '\n'
                        << Qt::flush;
            }
            break;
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

void EventPrinter::printUsage(const TurnUsage& usage)
{
    m_error << "· " << usage.steps << " turns, " << QString::number(usage.seconds, 'f', 1) << 's';

    if (m_contextTokens > 0)
    {
        m_error << ", ctx " << formatTokens(m_contextTokens);
    }
    if (m_contextTokens > 0 && usage.contextWindow > 0)
    {
        m_error << '/' << formatTokens(usage.contextWindow) << " ("
                << QString::number(usage.contextPercent(m_contextTokens), 'f', 1) << "%)";
    }

    m_error << '\n'
            << "· in " << usage.input << ", cache " << usage.cacheWritten << " new + "
            << usage.cacheRead << " read, out " << usage.output << '\n'
            << Qt::flush;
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
