#include "guild.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QProcess>

#include "claudecpp/command/claude.h"
#include "claudecpp/command/dockerstart.h"

Guild::Guild(const Workspace& workspace, QObject* parent)
    : QObject(parent)
    , m_workspace(workspace)
    , m_image(AgentContainer::imageFromEnvironment())
{
    connect(&m_runner, &CommandRunner::messageReceived, this, &Guild::messageReceived);
    connect(&m_runner, &CommandRunner::invalidLineReceived, this, &Guild::invalidLineReceived);
    connect(&m_runner, &CommandRunner::finished, this, &Guild::finished);
    connect(&m_runner, &CommandRunner::failed, this, &Guild::failed);
}

QStringList Guild::agents() const { return m_workspace.agentNames(); }

QList<TaskDirectory> Guild::tasks(TaskStatus status) const { return m_workspace.tasks(status); }

bool Guild::isBusy() const { return m_runner.isRunning(); }

QString Guild::standardError() const { return m_runner.standardError(); }

void Guild::up(const QString& agent)
{
    const AgentDirectory directory = m_workspace.agent(agent);
    if (!directory.isValid())
    {
        emit failed(QStringLiteral("unknown agent: ") + agent);
        return;
    }
    if (isBusy())
    {
        emit failed(QStringLiteral("already running"));
        return;
    }

    QDir().mkpath(directory.homePath());

    const AgentContainer container(m_workspace, directory, m_image);
    trustWorkdir(container);

    if (containerExists(container.name()))
    {
        m_runner.start(DockerStart(container.name()));
    }
    else
    {
        m_runner.start(container.createCommand());
    }
    m_runner.closeInput();
}

void Guild::run(const QString& agent, const QString& prompt)
{
    const AgentDirectory directory = m_workspace.agent(agent);
    if (!directory.isValid())
    {
        emit failed(QStringLiteral("unknown agent: ") + agent);
        return;
    }
    if (isBusy())
    {
        emit failed(QStringLiteral("already running"));
        return;
    }

    const AgentContainer container(m_workspace, directory, m_image);

    Claude claude;
    claude.print()
        .verbose()
        .outputFormat(OutputFormat::StreamJson)
        .permissionMode(PermissionMode::DontAsk)
        .addDir(container.rootDirectory());

    if (container.hasSession())
    {
        claude.resume(directory.sessionId());
    }
    else
    {
        claude.sessionId(directory.sessionId());
    }

    if (container.hasSharedPool())
    {
        claude.addDir(container.sharedDirectory());
    }

    m_runner.start(container.execCommand(claude));
    m_runner.writeInput(prompt);
    m_runner.closeInput();
}

void Guild::cancel() { m_runner.cancel(); }

bool Guild::containerExists(const QString& name) const
{
    QProcess docker;
    docker.start(QStringLiteral("docker"),
                 { QStringLiteral("ps"), QStringLiteral("--all"), QStringLiteral("--quiet"),
                   QStringLiteral("--filter"),
                   QStringLiteral("name=^") + name + QLatin1Char('$') });

    if (!docker.waitForFinished(5000))
    {
        docker.kill();
        return false;
    }

    return !docker.readAllStandardOutput().trimmed().isEmpty();
}

void Guild::trustWorkdir(const AgentContainer& container)
{
    QFile file(container.configFile());

    QJsonObject root;
    if (file.open(QIODevice::ReadOnly))
    {
        root = QJsonDocument::fromJson(file.readAll()).object();
        file.close();
    }

    QJsonObject projects = root.value(QStringLiteral("projects")).toObject();
    QJsonObject project = projects.value(container.workdir()).toObject();
    if (project.value(QStringLiteral("hasTrustDialogAccepted")).toBool())
    {
        return;
    }

    project.insert(QStringLiteral("hasTrustDialogAccepted"), true);
    projects.insert(container.workdir(), project);
    root.insert(QStringLiteral("projects"), projects);

    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        file.write(QJsonDocument(root).toJson());
    }
}
