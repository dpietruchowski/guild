#include "agentcontainer.h"

#include <QFileInfo>

static const QString WORKDIR = QStringLiteral("/work");
static const QString SHARED_DIRECTORY = QStringLiteral("/guild");
static const QString ROOT_DIRECTORY = QStringLiteral("/");
static const QString CONTAINER_HOME = QStringLiteral("/home/agent");
static const QString TOKEN_VARIABLE = QStringLiteral("CLAUDE_CODE_OAUTH_TOKEN");

AgentContainer::AgentContainer(const Workspace& workspace, const AgentDirectory& agent,
                               const QString& image)
    : m_workspace(workspace)
    , m_agent(agent)
    , m_image(image)
{
}

QString AgentContainer::imageFromEnvironment()
{
    const QString image = qEnvironmentVariable("GUILD_IMAGE");
    if (!image.isEmpty())
    {
        return image;
    }
    return QStringLiteral("guild-agent:latest");
}

QString AgentContainer::name() const { return QStringLiteral("guild-") + m_agent.name(); }

QString AgentContainer::workdir() const { return WORKDIR; }

QString AgentContainer::sharedDirectory() const { return SHARED_DIRECTORY; }

QString AgentContainer::rootDirectory() const { return ROOT_DIRECTORY; }

bool AgentContainer::hasSharedPool() const
{
    return QFileInfo(m_workspace.sharedSkillsPath()).isDir();
}

bool AgentContainer::hasSharedPrompts() const
{
    return QFileInfo(m_workspace.sharedPromptsPath()).isDir();
}

bool AgentContainer::hasTasks() const { return QFileInfo(m_workspace.tasksPath()).isDir(); }

QString AgentContainer::sessionFile() const
{
    if (m_agent.homePath().isEmpty())
    {
        return QString();
    }

    QString project = WORKDIR;
    project.replace(QLatin1Char('/'), QLatin1Char('-'));

    return m_agent.homePath() + QStringLiteral("/.claude/projects/") + project + QLatin1Char('/')
        + m_agent.sessionId() + QStringLiteral(".jsonl");
}

QString AgentContainer::configFile() const
{
    if (m_agent.homePath().isEmpty())
    {
        return QString();
    }
    return m_agent.homePath() + QStringLiteral("/.claude.json");
}

bool AgentContainer::hasSession() const
{
    const QString file = sessionFile();
    return !file.isEmpty() && QFileInfo(file).isFile();
}

DockerRun AgentContainer::createCommand() const
{
    DockerRun run(m_image);
    run.name(name())
        .detach()
        .env(QStringLiteral("HOME"), CONTAINER_HOME)
        .passEnv(TOKEN_VARIABLE)
        .mount(m_agent.path(), WORKDIR)
        .mount(m_agent.homePath(), CONTAINER_HOME);

    if (hasSharedPool())
    {
        run.mount(m_workspace.sharedSkillsPath(),
                  SHARED_DIRECTORY + QStringLiteral("/.claude/skills"), true);
    }
    if (hasSharedPrompts())
    {
        run.mount(m_workspace.sharedPromptsPath(), SHARED_DIRECTORY + QStringLiteral("/CLAUDE.d"),
                  true);
    }
    if (hasTasks())
    {
        run.mount(m_workspace.tasksPath(), SHARED_DIRECTORY + QStringLiteral("/tasks"));
    }

    run.workdir(WORKDIR).dropCapabilities().noNewPrivileges().run(QStringLiteral("sleep"),
                                                                  { QStringLiteral("infinity") });
    return run;
}

DockerExec AgentContainer::execCommand(const Command& command) const
{
    DockerExec exec(name());
    exec.interactive().workdir(WORKDIR).passEnv(TOKEN_VARIABLE).run(command);
    return exec;
}
