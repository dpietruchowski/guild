#include "guild.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QProcess>
#include <optional>

#include "claudecpp/command/dockerstop.h"
#include "guildcore/agent/mailbox.h"
#include "guildcore/agent/signature.h"

static constexpr int WATCHDOG_INTERVAL_MS = 2000;
static constexpr int DOCKER_TIMEOUT_MS = 10000;

static std::optional<QString> askDocker(const QStringList& arguments)
{
    QProcess docker;
    docker.start(QStringLiteral("docker"), arguments);

    if (!docker.waitForFinished(DOCKER_TIMEOUT_MS))
    {
        docker.kill();
        docker.waitForFinished();
        return std::nullopt;
    }
    if (docker.exitStatus() != QProcess::NormalExit || docker.exitCode() != 0)
    {
        return std::nullopt;
    }
    return QString::fromUtf8(docker.readAllStandardOutput()).trimmed();
}

Guild::Guild(const Workspace& workspace, QObject* parent)
    : QObject(parent)
    , m_workspace(workspace)
    , m_image(AgentContainer::imageFromEnvironment())
    , m_sender(AgentContainer::agentFromEnvironment())
{
    m_watchdog.setInterval(WATCHDOG_INTERVAL_MS);

    connect(&m_runner, &CommandRunner::messageReceived, this, &Guild::messageReceived);
    connect(&m_runner, &CommandRunner::invalidLineReceived, this, &Guild::invalidLineReceived);
    connect(&m_runner, &CommandRunner::finished, this, &Guild::finished);
    connect(&m_runner, &CommandRunner::failed, this, &Guild::failed);
    connect(&m_follower, &LogFollower::messageReceived, this, &Guild::handleLogMessage);
    connect(&m_follower, &LogFollower::invalidLineReceived, this, &Guild::invalidLineReceived);
    connect(&m_watchdog, &QTimer::timeout, this, &Guild::checkAwaitedAgent);
}

QStringList Guild::agents() const { return m_workspace.agentNames(); }

QList<TaskDirectory> Guild::tasks() const { return m_workspace.tasks(); }

AgentStatus Guild::status(const QString& agent) const
{
    const Mailbox mailbox(m_workspace.agent(agent).mailboxPath());

    AgentStatus status;
    status.name = agent;
    status.queued = mailbox.queuedCount();

    switch (containerState(agent))
    {
        case ContainerState::Unknown:
            status.state = AgentState::Unknown;
            break;
        case ContainerState::Missing:
        case ContainerState::Stopped:
            status.state = AgentState::Stopped;
            break;
        case ContainerState::Running:
            status.state
                = mailbox.currentMessage().isEmpty() ? AgentState::Idle : AgentState::Working;
            break;
    }
    return status;
}

bool Guild::isBusy() const { return m_runner.isRunning() || m_follower.isOpen(); }

QString Guild::standardError() const { return m_runner.standardError(); }

void Guild::up(const QString& agent)
{
    if (!canStart({ agent }))
    {
        return;
    }

    const ContainerState state = containerState(agent);
    if (state == ContainerState::Unknown)
    {
        emit failed(QStringLiteral("docker does not answer"));
        return;
    }
    if (state == ContainerState::Running)
    {
        emit finished(0);
        return;
    }
    if (!AgentContainer::hasTokenInEnvironment())
    {
        emit failed(AgentContainer::tokenVariable()
                    + QStringLiteral(" is not set or empty; get one with: claude setup-token"));
        return;
    }

    const AgentDirectory directory = m_workspace.agent(agent);
    const AgentContainer container(m_workspace, directory, m_image);

    if (state == ContainerState::Stopped
        && !askDocker({ QStringLiteral("rm"), QStringLiteral("--force"), container.name() }))
    {
        emit failed(QStringLiteral("cannot remove the old container: ") + container.name());
        return;
    }

    if (!QDir().mkpath(directory.homePath()) || !prepareMailboxes())
    {
        emit failed(QStringLiteral("cannot write to ") + m_workspace.agentsPath());
        return;
    }
    trustWorkdir(container);

    m_runner.start(container.createCommand(claudeCommand(container)));
    m_runner.closeInput();
}

void Guild::down(const QStringList& agents)
{
    if (!canStart(agents))
    {
        return;
    }

    QStringList containers;
    for (const QString& agent : agents)
    {
        const ContainerState state = containerState(agent);
        if (state == ContainerState::Unknown)
        {
            emit failed(QStringLiteral("docker does not answer"));
            return;
        }
        if (state != ContainerState::Missing)
        {
            containers.append(
                AgentContainer(m_workspace, m_workspace.agent(agent), m_image).name());
        }
    }

    if (containers.isEmpty())
    {
        emit finished(0);
        return;
    }

    m_runner.start(DockerStop(containers));
    m_runner.closeInput();
}

bool Guild::send(const QString& agent, const QString& text) const
{
    const AgentDirectory directory = m_workspace.agent(agent);
    return directory.isValid()
        && !Mailbox(directory.mailboxPath()).enqueue(signMessage(m_sender, text)).isEmpty();
}

void Guild::run(const QString& agent, const QString& prompt)
{
    if (!canStart({ agent }))
    {
        return;
    }

    const ContainerState state = containerState(agent);
    if (state != ContainerState::Running)
    {
        emit failed(state == ContainerState::Unknown ? QStringLiteral("docker does not answer")
                                                     : agent + QStringLiteral(" is not running"));
        return;
    }

    const Mailbox mailbox(m_workspace.agent(agent).mailboxPath());
    const qint64 offset = QFileInfo(mailbox.logFile()).size();
    const QString message = mailbox.enqueue(signMessage(m_sender, prompt));
    if (message.isEmpty())
    {
        emit failed(QStringLiteral("cannot write to the mailbox of ") + agent);
        return;
    }

    m_awaitedAgent = agent;
    m_awaitedMessage = message;
    m_awaitedStarted = false;
    m_follower.open(mailbox.logFile(), offset);
    m_follower.follow();
    m_watchdog.start();
}

void Guild::logs(const QString& agent, bool follow)
{
    if (!canStart({ agent }))
    {
        return;
    }

    m_follower.open(Mailbox(m_workspace.agent(agent).mailboxPath()).logFile());
    m_follower.read();
    if (follow)
    {
        m_follower.follow();
        return;
    }

    stopFollowing();
    emit finished(0);
}

bool Guild::canStart(const QStringList& agents)
{
    for (const QString& agent : agents)
    {
        if (!m_workspace.hasAgent(agent))
        {
            emit failed(QStringLiteral("unknown agent: ") + agent);
            return false;
        }
    }
    if (isBusy())
    {
        emit failed(QStringLiteral("already running"));
        return false;
    }
    return true;
}

bool Guild::prepareMailboxes() const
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

Claude Guild::claudeCommand(const AgentContainer& container) const
{
    Claude claude;
    claude.print()
        .verbose()
        .outputFormat(OutputFormat::StreamJson)
        .inputFormat(InputFormat::StreamJson)
        .permissionMode(PermissionMode::BypassPermissions)
        .addDir(container.rootDirectory());

    if (container.hasSharedPool())
    {
        claude.addDir(container.sharedDirectory());
    }
    return claude;
}

Guild::ContainerState Guild::containerState(const QString& agent) const
{
    const QString name = AgentContainer(m_workspace, m_workspace.agent(agent), m_image).name();
    const std::optional<QString> state
        = askDocker({ QStringLiteral("ps"), QStringLiteral("--all"), QStringLiteral("--filter"),
                      QStringLiteral("name=^") + name + QLatin1Char('$'),
                      QStringLiteral("--format"), QStringLiteral("{{.State}}") });

    if (!state)
    {
        return ContainerState::Unknown;
    }
    if (state->isEmpty())
    {
        return ContainerState::Missing;
    }
    return *state == QStringLiteral("running") ? ContainerState::Running : ContainerState::Stopped;
}

void Guild::handleLogMessage(const QJsonObject& message)
{
    if (m_awaitedMessage.isEmpty())
    {
        emit messageReceived(message);
        return;
    }

    const bool aboutAwaited
        = message.value(QStringLiteral("type")).toString() == QStringLiteral("guild")
        && message.value(QStringLiteral("message")).toString() == m_awaitedMessage;

    m_awaitedStarted = m_awaitedStarted || aboutAwaited;
    if (!m_awaitedStarted)
    {
        return;
    }

    emit messageReceived(message);

    if (aboutAwaited
        && message.value(QStringLiteral("event")).toString() == QStringLiteral("finished"))
    {
        stopFollowing();
        emit finished(message.value(QStringLiteral("exitCode")).toInt());
    }
}

void Guild::checkAwaitedAgent()
{
    const ContainerState state = containerState(m_awaitedAgent);
    if (state == ContainerState::Running || state == ContainerState::Unknown)
    {
        return;
    }

    m_follower.read();
    if (!m_follower.isOpen())
    {
        return;
    }

    const QString agent = m_awaitedAgent;
    stopFollowing();
    emit failed(agent + QStringLiteral(" stopped before finishing the turn"));
}

void Guild::stopFollowing()
{
    m_follower.stop();
    m_watchdog.stop();
    m_awaitedAgent.clear();
    m_awaitedMessage.clear();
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
