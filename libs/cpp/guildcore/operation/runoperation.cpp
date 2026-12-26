#include "runoperation.h"

#include <QFileInfo>

static constexpr int WATCHDOG_INTERVAL_MS = 2000;

RunOperation::RunOperation(const Workspace& workspace, const QString& agent, const QString& message)
    : Operation(workspace, { agent })
    , m_agent(agent)
    , m_message(message)
    , m_mailbox(workspace.agent(agent).mailboxPath())
{
    m_watchdog.setInterval(WATCHDOG_INTERVAL_MS);

    connect(&m_query, &ContainerQuery::finished, this, &RunOperation::handleState);
    connect(&m_watchdog, &QTimer::timeout, &m_query, &ContainerQuery::start);
    connect(&m_follower, &LogFollower::messageReceived, this, &RunOperation::handleLogMessage);
    connect(&m_follower, &LogFollower::invalidLineReceived, this, &Operation::invalidLineReceived);
}

void RunOperation::begin() { m_query.start(); }

void RunOperation::handleState()
{
    if (m_messageId.isEmpty())
    {
        sendMessage();
        return;
    }
    failIfStopped();
}

void RunOperation::sendMessage()
{
    const ContainerState state = m_query.state(m_agent);
    if (state != ContainerState::Running)
    {
        emit failed(state == ContainerState::Unknown ? QStringLiteral("docker does not answer")
                                                     : m_agent + QStringLiteral(" is not running"));
        return;
    }

    const qint64 offset = QFileInfo(m_mailbox.logFile()).size();
    m_messageId = m_mailbox.enqueue(m_message);
    if (m_messageId.isEmpty())
    {
        emit failed(QStringLiteral("cannot write to the mailbox of ") + m_agent);
        return;
    }

    m_follower.open(m_mailbox.logFile(), offset);
    m_follower.follow();
    m_watchdog.start();
}

void RunOperation::handleLogMessage(const QJsonObject& message)
{
    const bool aboutThisTurn
        = message.value(QStringLiteral("type")).toString() == QStringLiteral("guild")
        && message.value(QStringLiteral("message")).toString() == m_messageId;

    m_turnStarted = m_turnStarted || aboutThisTurn;
    if (!m_turnStarted)
    {
        return;
    }

    emit messageReceived(message);

    if (aboutThisTurn
        && message.value(QStringLiteral("event")).toString() == QStringLiteral("finished"))
    {
        stopFollowing();
        emit finished(message.value(QStringLiteral("exitCode")).toInt(), QString());
    }
}

void RunOperation::failIfStopped()
{
    const ContainerState state = m_query.state(m_agent);
    if (state == ContainerState::Running || state == ContainerState::Unknown)
    {
        return;
    }

    m_follower.read();
    if (!m_follower.isOpen())
    {
        return;
    }

    stopFollowing();
    emit failed(m_agent + QStringLiteral(" stopped before finishing the turn"));
}

void RunOperation::stopFollowing()
{
    m_follower.stop();
    m_watchdog.stop();
}
