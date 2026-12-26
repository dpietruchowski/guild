#include "logfollower.h"

static constexpr int POLL_INTERVAL_MS = 100;

LogFollower::LogFollower(QObject* parent)
    : QObject(parent)
{
    m_timer.setInterval(POLL_INTERVAL_MS);
    connect(&m_timer, &QTimer::timeout, this, &LogFollower::read);
}

void LogFollower::open(const QString& path, qint64 offset)
{
    m_path = path;
    m_offset = offset;
    m_parser.reset();
    m_open = true;
}

void LogFollower::follow() { m_timer.start(); }

void LogFollower::read()
{
    QFile file(m_path);
    if (!m_open || !file.open(QIODevice::ReadOnly))
    {
        return;
    }
    if (file.size() < m_offset)
    {
        m_offset = 0;
        m_parser.reset();
    }
    if (!file.seek(m_offset))
    {
        return;
    }

    const QByteArray data = file.readAll();
    m_offset += data.size();

    const ParseResult result = m_parser.feed(data);
    for (const QString& line : result.invalidLines)
    {
        emit invalidLineReceived(line);
    }
    for (const QJsonObject& message : result.events)
    {
        if (!m_open)
        {
            return;
        }
        emit messageReceived(message);
    }
}

void LogFollower::stop()
{
    m_open = false;
    m_timer.stop();
}

bool LogFollower::isOpen() const { return m_open; }
