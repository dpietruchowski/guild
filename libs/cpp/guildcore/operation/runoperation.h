#pragma once
#include <QTimer>

#include "guildcore/agent/containerquery.h"
#include "guildcore/agent/logfollower.h"
#include "guildcore/agent/mailbox.h"
#include "operation.h"

class RunOperation : public Operation
{
    Q_OBJECT

public:
    RunOperation(const Workspace& workspace, const QString& agent, const QString& message);

protected:
    void begin() override;

private:
    void handleState();
    void sendMessage();
    void handleLogMessage(const QJsonObject& message);
    void failIfStopped();
    void stopFollowing();

    QString m_agent;
    QString m_message;
    Mailbox m_mailbox;
    ContainerQuery m_query;
    LogFollower m_follower;
    QTimer m_watchdog;
    QString m_messageId;
    bool m_turnStarted = false;
};
