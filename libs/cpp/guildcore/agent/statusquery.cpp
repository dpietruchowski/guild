#include "statusquery.h"

#include "mailbox.h"

QString agentStateName(AgentState state)
{
    switch (state)
    {
        case AgentState::Unknown:
            return QStringLiteral("unknown");
        case AgentState::Stopped:
            return QStringLiteral("stopped");
        case AgentState::Idle:
            return QStringLiteral("idle");
        case AgentState::Working:
            return QStringLiteral("working");
    }
    return QString();
}

StatusQuery::StatusQuery(const Workspace& workspace, QObject* parent)
    : QObject(parent)
    , m_workspace(workspace)
{
    connect(&m_containers, &ContainerQuery::finished, this, &StatusQuery::collect);
}

void StatusQuery::start() { m_containers.start(); }

AgentStatus StatusQuery::status(const QString& agent) const
{
    const Mailbox mailbox(m_workspace.agent(agent).mailboxPath());

    AgentStatus status;
    status.name = agent;
    status.queued = mailbox.queuedCount();

    switch (m_containers.state(agent))
    {
        case ContainerState::Unknown:
            status.state = AgentState::Unknown;
            break;
        case ContainerState::Missing:
        case ContainerState::Stopped:
            status.state = AgentState::Stopped;
            break;
        case ContainerState::Running:
            status.state
                = mailbox.currentMessage().isEmpty() ? AgentState::Idle : AgentState::Working;
            break;
    }
    return status;
}

void StatusQuery::collect()
{
    QList<AgentStatus> statuses;
    for (const QString& agent : m_workspace.agentNames())
    {
        statuses.append(status(agent));
    }
    emit finished(statuses);
}
