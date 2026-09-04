#include "workspace.h"

#include <QDir>
#include <QFileInfo>
#include <algorithm>

Workspace::Workspace(const QString& path)
    : m_path(QDir::cleanPath(path))
{
}

Workspace Workspace::fromEnvironment()
{
    const QString home = qEnvironmentVariable("GUILD_HOME");
    if (!home.isEmpty())
    {
        return Workspace(home);
    }
    return Workspace(QDir::homePath() + QStringLiteral("/.guild"));
}

bool Workspace::exists() const { return QFileInfo(m_path).isDir(); }

QString Workspace::path() const { return m_path; }

QString Workspace::agentsPath() const { return m_path + QStringLiteral("/agents"); }

QString Workspace::tasksPath() const { return m_path + QStringLiteral("/tasks"); }

QString Workspace::sharedPromptsPath() const { return m_path + QStringLiteral("/CLAUDE.d"); }

QString Workspace::sharedSkillsPath() const { return m_path + QStringLiteral("/.claude/skills"); }

QStringList Workspace::agentNames() const
{
    return QDir(agentsPath()).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
}

bool Workspace::hasAgent(const QString& name) const { return agent(name).isValid(); }

AgentDirectory Workspace::agent(const QString& name) const
{
    return AgentDirectory(name, agentsPath() + QLatin1Char('/') + name);
}

QList<TaskDirectory> Workspace::tasks(TaskStatus status) const
{
    const QString directory = tasksPath() + QLatin1Char('/') + taskStatusName(status);

    QList<TaskDirectory> found;
    for (const QString& name :
         QDir(directory).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
    {
        const TaskDirectory task(name, directory + QLatin1Char('/') + name, status);
        if (task.isValid())
        {
            found.append(task);
        }
    }

    std::stable_sort(found.begin(), found.end(),
                     [](const TaskDirectory& left, const TaskDirectory& right)
                     { return left.priority() > right.priority(); });

    return found;
}

TaskDirectory Workspace::task(const QString& name) const
{
    for (const TaskStatus status : { TaskStatus::Open, TaskStatus::Done })
    {
        const TaskDirectory task(
            name, tasksPath() + QLatin1Char('/') + taskStatusName(status) + QLatin1Char('/') + name,
            status);
        if (task.isValid())
        {
            return task;
        }
    }
    return TaskDirectory();
}
