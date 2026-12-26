#pragma once
#include <QString>

#include "claudecpp/command/command.h"
#include "claudecpp/command/dockerrun.h"
#include "guildcore/workspace/agentdirectory.h"
#include "guildcore/workspace/workspace.h"

class AgentContainer
{
public:
    AgentContainer(const Workspace& workspace, const AgentDirectory& agent, const QString& image);

    static QString imageFromEnvironment();
    static bool hasTokenInEnvironment();
    static QString tokenVariable();
    static QString agentFromEnvironment();
    static QString nameFor(const QString& agent);

    QString name() const;
    QString workdir() const;
    QString sharedDirectory() const;
    QString rootDirectory() const;
    bool hasSharedPool() const;
    bool hasSharedPrompts() const;
    bool hasTasks() const;

    QString configFile() const;

    DockerRun createCommand(const Command& claude) const;

private:
    Workspace m_workspace;
    AgentDirectory m_agent;
    QString m_image;
};
