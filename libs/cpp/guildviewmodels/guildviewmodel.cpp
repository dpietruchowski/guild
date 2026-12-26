#include "guildviewmodel.h"

#include <QDir>

static constexpr int STATUS_INTERVAL_MS = 2000;

GuildViewModel::GuildViewModel(const Workspace& workspace, QObject* parent)
    : QObject(parent)
    , m_guild(workspace)
    , m_agents(m_guild)
    , m_statusQuery(workspace)
{
    connect(&m_statusQuery, &StatusQuery::finished, this,
            [this](const QList<AgentStatus>& statuses)
            {
                m_querying = false;
                if (m_refreshAgain)
                {
                    m_refreshAgain = false;
                    refresh();
                    return;
                }
                m_agents.applyStatuses(statuses);
                if (!m_current)
                {
                    setCurrent(m_agents.at(0));
                }
            });
    connect(&m_agents, &AgentListModel::statusOutdated, this, &GuildViewModel::refresh);
    connect(&m_agents, &AgentListModel::agentAboutToBeRemoved, this,
            [this](AgentViewModel* agent)
            {
                if (agent == m_current)
                {
                    setCurrent(m_agents.at(0));
                }
            });
    connect(&m_timer, &QTimer::timeout, this,
            [this]()
            {
                if (!m_querying)
                {
                    refresh();
                }
            });

    setCurrent(m_agents.at(0));
    m_timer.start(STATUS_INTERVAL_MS);
    refresh();
}

QString GuildViewModel::home() const { return QDir::cleanPath(m_guild.workspace().path()); }

AgentListModel* GuildViewModel::agents() { return &m_agents; }

AgentViewModel* GuildViewModel::current() const { return m_current; }

void GuildViewModel::select(const QString& name)
{
    if (AgentViewModel* agent = m_agents.find(name))
    {
        setCurrent(agent);
    }
}

void GuildViewModel::selectNeighbour(int step)
{
    if (AgentViewModel* agent = m_agents.at(m_agents.indexOf(m_current) + step))
    {
        setCurrent(agent);
    }
}

void GuildViewModel::setCurrent(AgentViewModel* agent)
{
    if (agent == m_current)
    {
        return;
    }
    if (m_current)
    {
        m_current->setViewed(false);
    }
    m_current = agent;
    if (m_current)
    {
        m_current->setViewed(true);
    }
    emit currentChanged();
}

void GuildViewModel::refresh()
{
    if (m_querying)
    {
        m_refreshAgain = true;
        return;
    }
    m_querying = true;
    m_statusQuery.start();
}
