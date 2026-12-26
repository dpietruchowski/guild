#include "guild.h"

#include "guildcore/agent/agentcontainer.h"
#include "guildcore/agent/signature.h"
#include "guildcore/operation/downoperation.h"
#include "guildcore/operation/logsoperation.h"
#include "guildcore/operation/runoperation.h"
#include "guildcore/operation/upoperation.h"

Guild::Guild(const Workspace& workspace)
    : m_workspace(workspace)
    , m_image(AgentContainer::imageFromEnvironment())
    , m_sender(AgentContainer::agentFromEnvironment())
{
}

const Workspace& Guild::workspace() const { return m_workspace; }

QStringList Guild::agents() const { return m_workspace.agentNames(); }

QList<TaskDirectory> Guild::tasks() const { return m_workspace.tasks(); }

QList<QueuedMessage> Guild::queued(const QString& agent) const
{
    const AgentDirectory directory = m_workspace.agent(agent);
    return directory.isValid() ? Mailbox(directory.mailboxPath()).queued() : QList<QueuedMessage>();
}

bool Guild::send(const QString& agent, const QString& text) const
{
    const AgentDirectory directory = m_workspace.agent(agent);
    return directory.isValid()
        && !Mailbox(directory.mailboxPath()).enqueue(signMessage(m_sender, text)).isEmpty();
}

std::unique_ptr<Operation> Guild::up(const QString& agent) const
{
    return std::make_unique<UpOperation>(m_workspace, agent, m_image);
}

std::unique_ptr<Operation> Guild::down(const QStringList& agents) const
{
    return std::make_unique<DownOperation>(m_workspace, agents);
}

std::unique_ptr<Operation> Guild::run(const QString& agent, const QString& text) const
{
    return std::make_unique<RunOperation>(m_workspace, agent, signMessage(m_sender, text));
}

std::unique_ptr<Operation> Guild::logs(const QString& agent, bool follow) const
{
    return std::make_unique<LogsOperation>(m_workspace, agent, follow);
}
