#pragma once
#include <QObject>
#include <QString>
#include <QTimer>

#include "agentlistmodel.h"
#include "guildcore/agent/statusquery.h"
#include "guildcore/guild.h"

class GuildViewModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString home READ home CONSTANT)
    Q_PROPERTY(AgentListModel* agents READ agents CONSTANT)
    Q_PROPERTY(AgentViewModel* current READ current NOTIFY currentChanged)

public:
    explicit GuildViewModel(const Workspace& workspace, QObject* parent = nullptr);

    QString home() const;
    AgentListModel* agents();
    AgentViewModel* current() const;

    Q_INVOKABLE void select(const QString& name);
    Q_INVOKABLE void selectNeighbour(int step);

signals:
    void currentChanged();

private:
    void setCurrent(AgentViewModel* agent);
    void refresh();

    const Guild m_guild;
    AgentListModel m_agents;
    StatusQuery m_statusQuery;
    QTimer m_timer;
    AgentViewModel* m_current = nullptr;
    bool m_querying = false;
    bool m_refreshAgain = false;
};
