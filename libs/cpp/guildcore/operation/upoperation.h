#pragma once
#include "claudecpp/command/claude.h"
#include "claudecpp/process/commandrunner.h"
#include "guildcore/agent/agentcontainer.h"
#include "guildcore/agent/containerquery.h"
#include "operation.h"

class UpOperation : public Operation
{
    Q_OBJECT

public:
    UpOperation(const Workspace& workspace, const QString& agent, const QString& image);

protected:
    void begin() override;

private:
    void handleState();
    void createContainer();
    void trustWorkdir() const;
    Claude claudeCommand() const;
    bool prepareMailboxes() const;

    QString m_agent;
    AgentContainer m_container;
    ContainerQuery m_query;
    CommandRunner m_remover;
    CommandRunner m_creator;
};
