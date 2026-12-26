#include "upoperation.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>

#include "claudecpp/command/dockerremove.h"
#include "guildcore/agent/mailbox.h"

UpOperation::UpOperation(const Workspace& workspace, const QString& agent, const QString& image)
    : Operation(workspace, { agent })
    , m_agent(agent)
    , m_container(workspace, workspace.agent(agent), image)
{
    const auto removalFailed = [this]()
    { emit failed(QStringLiteral("cannot remove the old container: ") + m_container.name()); };

    connect(&m_query, &ContainerQuery::finished, this, &UpOperation::handleState);
    connect(&m_remover, &CommandRunner::failed, this, removalFailed);
    connect(&m_remover, &CommandRunner::finished, this,
            [this, removalFailed](int exitCode)
            {
                if (exitCode != 0)
                {
                    removalFailed();
                    return;
                }
                createContainer();
            });
    connect(&m_creator, &CommandRunner::failed, this, &Operation::failed);
    connect(&m_creator, &CommandRunner::finished, this,
            [this](int exitCode) { emit finished(exitCode, m_creator.standardError()); });
}

void UpOperation::begin() { m_query.start(); }

void UpOperation::handleState()
{
    const ContainerState state = m_query.state(m_agent);
    if (state == ContainerState::Unknown)
    {
        emit failed(QStringLiteral("docker does not answer"));
        return;
    }
    if (state == ContainerState::Running)
    {
        emit finished(0, QString());
        return;
    }
    if (!AgentContainer::hasTokenInEnvironment())
    {
        emit failed(AgentContainer::tokenVariable()
                    + QStringLiteral(" is not set or empty; get one with: claude setup-token"));
        return;
    }

    if (state == ContainerState::Stopped)
    {
        m_remover.start(DockerRemove(m_container.name()));
        return;
    }
    createContainer();
}

void UpOperation::createContainer()
{
    if (!QDir().mkpath(m_workspace.agent(m_agent).homePath()) || !prepareMailboxes())
    {
        emit failed(QStringLiteral("cannot write to ") + m_workspace.agentsPath());
        return;
    }
    trustWorkdir();

    m_creator.start(m_container.createCommand(claudeCommand()));
    m_creator.closeInput();
}

bool UpOperation::prepareMailboxes() const
{
    for (const QString& agent : m_workspace.agentNames())
    {
        if (!Mailbox(m_workspace.agent(agent).mailboxPath()).prepare())
        {
            return false;
        }
    }
    return true;
}

Claude UpOperation::claudeCommand() const
{
    Claude claude;
    claude.print()
        .verbose()
        .outputFormat(OutputFormat::StreamJson)
        .inputFormat(InputFormat::StreamJson)
        .permissionMode(PermissionMode::BypassPermissions)
        .addDir(m_container.rootDirectory());

    if (m_container.hasSharedPool())
    {
        claude.addDir(m_container.sharedDirectory());
    }
    return claude;
}

void UpOperation::trustWorkdir() const
{
    QFile file(m_container.configFile());

    QJsonObject root;
    if (file.open(QIODevice::ReadOnly))
    {
        root = QJsonDocument::fromJson(file.readAll()).object();
        file.close();
    }

    QJsonObject projects = root.value(QStringLiteral("projects")).toObject();
    QJsonObject project = projects.value(m_container.workdir()).toObject();
    if (project.value(QStringLiteral("hasTrustDialogAccepted")).toBool())
    {
        return;
    }

    project.insert(QStringLiteral("hasTrustDialogAccepted"), true);
    projects.insert(m_container.workdir(), project);
    root.insert(QStringLiteral("projects"), projects);

    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        file.write(QJsonDocument(root).toJson());
    }
}
