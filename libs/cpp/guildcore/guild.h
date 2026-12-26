#pragma once
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

#include "claudecpp/command/claude.h"
#include "claudecpp/process/commandrunner.h"
#include "guildcore/agent/agentcontainer.h"
#include "guildcore/agent/logfollower.h"
#include "guildcore/workspace/workspace.h"

enum class AgentState
{
    Unknown,
    Stopped,
    Idle,
    Working
};

struct AgentStatus
{
    QString name;
    AgentState state = AgentState::Unknown;
    int queued = 0;
};

class Guild : public QObject
{
    Q_OBJECT

public:
    explicit Guild(const Workspace& workspace, QObject* parent = nullptr);

    QStringList agents() const;
    QList<TaskDirectory> tasks() const;
    AgentStatus status(const QString& agent) const;
    bool isBusy() const;
    QString standardError() const;

    void up(const QString& agent);
    void down(const QStringList& agents);
    bool send(const QString& agent, const QString& text) const;
    void run(const QString& agent, const QString& prompt);
    void logs(const QString& agent, bool follow);

signals:
    void messageReceived(const QJsonObject& message);
    void invalidLineReceived(const QString& line);
    void finished(int exitCode);
    void failed(const QString& reason);

private:
    enum class ContainerState
    {
        Unknown,
        Missing,
        Stopped,
        Running
    };

    bool canStart(const QStringList& agents);
    void trustWorkdir(const AgentContainer& container);
    Claude claudeCommand(const AgentContainer& container) const;
    bool prepareMailboxes() const;
    ContainerState containerState(const QString& agent) const;
    void handleLogMessage(const QJsonObject& message);
    void checkAwaitedAgent();
    void stopFollowing();

    Workspace m_workspace;
    QString m_image;
    QString m_sender;
    CommandRunner m_runner;
    LogFollower m_follower;
    QTimer m_watchdog;
    QString m_awaitedAgent;
    QString m_awaitedMessage;
    bool m_awaitedStarted = false;
};
