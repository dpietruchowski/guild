#pragma once
#include <QAbstractListModel>
#include <QList>

#include "agentviewmodel.h"

class AgentListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role
    {
        AgentRole = Qt::UserRole + 1
    };

    explicit AgentListModel(const Guild& guild, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setNames(const QStringList& names);
    void applyStatuses(const QList<AgentStatus>& statuses);

    AgentViewModel* find(const QString& name) const;
    AgentViewModel* at(int row) const;
    int indexOf(const AgentViewModel* agent) const;

signals:
    void agentAboutToBeRemoved(AgentViewModel* agent);
    void statusOutdated();

private:
    void add(int row, const QString& name);
    void deliver(const AgentViewModel* receiver, const QueuedMessage& message);

    const Guild& m_guild;
    QList<AgentViewModel*> m_agents;
};
