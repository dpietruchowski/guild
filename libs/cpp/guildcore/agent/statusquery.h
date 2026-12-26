#pragma once
#include <QList>
#include <QObject>
#include <QString>

#include "containerquery.h"
#include "guildcore/workspace/workspace.h"

enum class AgentState
{
    Unknown,
    Stopped,
    Idle,
    Working
};

QString agentStateName(AgentState state);

struct AgentStatus
{
    QString name;
    AgentState state = AgentState::Unknown;
    int queued = 0;
};

class StatusQuery : public QObject
{
    Q_OBJECT

public:
    explicit StatusQuery(const Workspace& workspace, QObject* parent = nullptr);

    void start();

signals:
    void finished(const QList<AgentStatus>& statuses);

private:
    AgentStatus status(const QString& agent) const;
    void collect();

    Workspace m_workspace;
    ContainerQuery m_containers;
};
