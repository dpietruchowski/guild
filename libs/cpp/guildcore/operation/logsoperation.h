#pragma once
#include "guildcore/agent/logfollower.h"
#include "operation.h"

class LogsOperation : public Operation
{
    Q_OBJECT

public:
    LogsOperation(const Workspace& workspace, const QString& agent, bool follow);

protected:
    void begin() override;

private:
    QString m_logFile;
    bool m_follow;
    LogFollower m_follower;
};
