#include "downoperation.h"

#include "claudecpp/command/dockerstop.h"
#include "guildcore/agent/agentcontainer.h"

DownOperation::DownOperation(const Workspace& workspace, const QStringList& agents)
    : Operation(workspace, agents)
{
    connect(&m_query, &ContainerQuery::finished, this, &DownOperation::stopContainers);
    connect(&m_runner, &CommandRunner::failed, this, &Operation::failed);
    connect(&m_runner, &CommandRunner::finished, this,
            [this](int exitCode) { emit finished(exitCode, m_runner.standardError()); });
}

void DownOperation::begin() { m_query.start(); }

void DownOperation::stopContainers()
{
    QStringList containers;
    for (const QString& agent : m_agents)
    {
        const ContainerState state = m_query.state(agent);
        if (state == ContainerState::Unknown)
        {
            emit failed(QStringLiteral("docker does not answer"));
            return;
        }
        if (state != ContainerState::Missing)
        {
            containers.append(AgentContainer::nameFor(agent));
        }
    }

    if (containers.isEmpty())
    {
        emit finished(0, QString());
        return;
    }
    m_runner.start(DockerStop(containers));
    m_runner.closeInput();
}
