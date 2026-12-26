#include "agentlistmodel.h"

#include "guildcore/agent/signature.h"

AgentListModel::AgentListModel(const Guild& guild, QObject* parent)
    : QAbstractListModel(parent)
    , m_guild(guild)
{
    setNames(guild.agents());
}

int AgentListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : int(m_agents.size());
}

QVariant AgentListModel::data(const QModelIndex& index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid) || role != AgentRole)
    {
        return QVariant();
    }
    return QVariant::fromValue(m_agents.at(index.row()));
}

QHash<int, QByteArray> AgentListModel::roleNames() const { return { { AgentRole, "agent" } }; }

void AgentListModel::setNames(const QStringList& names)
{
    for (int row = int(m_agents.size()) - 1; row >= 0; --row)
    {
        AgentViewModel* agent = m_agents.at(row);
        if (!names.contains(agent->name()))
        {
            beginRemoveRows(QModelIndex(), row, row);
            m_agents.removeAt(row);
            endRemoveRows();
            emit agentAboutToBeRemoved(agent);
            agent->deleteLater();
        }
    }

    for (int row = 0; row < names.size(); ++row)
    {
        if (row >= m_agents.size() || m_agents.at(row)->name() != names.at(row))
        {
            add(row, names.at(row));
        }
    }
}

void AgentListModel::add(int row, const QString& name)
{
    auto* agent = new AgentViewModel(m_guild, name, this);
    connect(agent, &AgentViewModel::statusOutdated, this, &AgentListModel::statusOutdated);
    connect(agent, &AgentViewModel::mailReceived, this,
            [this, agent](const QueuedMessage& message) { deliver(agent, message); });

    beginInsertRows(QModelIndex(), row, row);
    m_agents.insert(row, agent);
    endInsertRows();

    for (const AgentViewModel* receiver : m_agents)
    {
        for (const QueuedMessage& message : receiver->receivedMail())
        {
            deliver(receiver, message);
        }
    }
}

void AgentListModel::deliver(const AgentViewModel* receiver, const QueuedMessage& message)
{
    if (AgentViewModel* sender = find(messageSender(message.text)))
    {
        sender->conversation()->addSentMail(receiver->name(), message);
    }
}

void AgentListModel::applyStatuses(const QList<AgentStatus>& statuses)
{
    QStringList names;
    for (const AgentStatus& status : statuses)
    {
        names.append(status.name);
    }
    setNames(names);

    for (const AgentStatus& status : statuses)
    {
        find(status.name)->applyStatus(status);
    }
}

AgentViewModel* AgentListModel::find(const QString& name) const
{
    for (AgentViewModel* agent : m_agents)
    {
        if (agent->name() == name)
        {
            return agent;
        }
    }
    return nullptr;
}

AgentViewModel* AgentListModel::at(int row) const { return m_agents.value(row); }

int AgentListModel::indexOf(const AgentViewModel* agent) const
{
    for (int row = 0; row < m_agents.size(); ++row)
    {
        if (m_agents.at(row) == agent)
        {
            return row;
        }
    }
    return -1;
}
