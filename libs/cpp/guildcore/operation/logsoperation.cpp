#include "logsoperation.h"

#include "guildcore/agent/mailbox.h"

LogsOperation::LogsOperation(const Workspace& workspace, const QString& agent, bool follow)
    : Operation(workspace, { agent })
    , m_logFile(Mailbox(workspace.agent(agent).mailboxPath()).logFile())
    , m_follow(follow)
{
    connect(&m_follower, &LogFollower::messageReceived, this, &Operation::messageReceived);
    connect(&m_follower, &LogFollower::invalidLineReceived, this, &Operation::invalidLineReceived);
}

void LogsOperation::begin()
{
    m_follower.open(m_logFile);
    m_follower.read();
    if (m_follow)
    {
        m_follower.follow();
        return;
    }

    m_follower.stop();
    emit finished(0, QString());
}
