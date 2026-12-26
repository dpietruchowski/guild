#include "agentcontainer.h"

#include <QFileInfo>

#include "mailbox.h"

static const QString WORKDIR = QStringLiteral("/work");
static const QString SHARED_DIRECTORY = QStringLiteral("/guild");
static const QString ROOT_DIRECTORY = QStringLiteral("/");
static const QString CONTAINER_HOME = QStringLiteral("/home/agent");
static const QString MAILBOX_DIRECTORY = QStringLiteral("/work/mailbox");
static const QString WORKER = QStringLiteral("guild-worker");
static const QString TOKEN_VARIABLE = QStringLiteral("CLAUDE_CODE_OAUTH_TOKEN");
static const QString AGENT_VARIABLE = QStringLiteral("GUILD_AGENT");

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

bool AgentContainer::hasTokenInEnvironment()
{
    return !qEnvironmentVariable(TOKEN_VARIABLE.toLatin1().constData()).trimmed().isEmpty();
}

QString AgentContainer::tokenVariable() { return TOKEN_VARIABLE; }

QString AgentContainer::agentFromEnvironment()
{
    return qEnvironmentVariable(AGENT_VARIABLE.toLatin1().constData());
}

QString AgentContainer::nameFor(const QString& agent) { return QStringLiteral("guild-") + agent; }

QString AgentContainer::name() const { return nameFor(m_agent.name()); }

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

QString AgentContainer::configFile() const
{
    if (m_agent.homePath().isEmpty())
    {
        return QString();
    }
    return m_agent.homePath() + QStringLiteral("/.claude.json");
}

DockerRun AgentContainer::createCommand(const Command& claude) const
{
    QString project = WORKDIR;
    project.replace(QLatin1Char('/'), QLatin1Char('-'));
    const QString sessions = CONTAINER_HOME + QStringLiteral("/.claude/projects/") + project;

    DockerRun run(m_image);
    run.name(name())
        .detach()
        .init()
        .restart(QStringLiteral("unless-stopped"))
        .env(QStringLiteral("HOME"), CONTAINER_HOME)
        .env(QStringLiteral("GUILD_HOME"), SHARED_DIRECTORY)
        .env(AGENT_VARIABLE, m_agent.name())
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

    const Workspace inside(SHARED_DIRECTORY);
    for (const QString& teammate : m_workspace.agentNames())
    {
        if (teammate != m_agent.name())
        {
            run.mount(Mailbox(m_workspace.agent(teammate).mailboxPath()).inboxPath(),
                      Mailbox(inside.agent(teammate).mailboxPath()).inboxPath());
        }
    }

    run.workdir(WORKDIR).dropCapabilities().noNewPrivileges().run(
        WORKER,
        QStringList({ MAILBOX_DIRECTORY, sessions, m_agent.sessionId(), claude.program() })
            + claude.arguments());
    return run;
}
