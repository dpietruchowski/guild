#include "taskdirectory.h"

#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QStringList>

static const QString DELIMITER = QStringLiteral("---");

struct Frontmatter
{
    QHash<QString, QString> fields;
    QString body;
};

static bool isUsableName(const QString& name)
{
    if (name.isEmpty() || name.startsWith(QLatin1Char('.')))
    {
        return false;
    }
    return !name.contains(QLatin1Char('/')) && !name.contains(QLatin1Char('\\'));
}

static Frontmatter read(const QString& path)
{
    Frontmatter parsed;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        return parsed;
    }

    QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    if (lines.isEmpty() || lines.first().trimmed() != DELIMITER)
    {
        parsed.body = lines.join(QLatin1Char('\n')).trimmed();
        return parsed;
    }

    lines.removeFirst();
    while (!lines.isEmpty() && lines.first().trimmed() != DELIMITER)
    {
        const QString line = lines.takeFirst();
        const int separator = line.indexOf(QLatin1Char(':'));
        if (separator <= 0)
        {
            continue;
        }
        parsed.fields.insert(line.left(separator).trimmed().toLower(),
                             line.mid(separator + 1).trimmed());
    }

    if (!lines.isEmpty())
    {
        lines.removeFirst();
    }

    parsed.body = lines.join(QLatin1Char('\n')).trimmed();
    return parsed;
}

QString taskStatusName(TaskStatus status)
{
    switch (status)
    {
        case TaskStatus::InProgress:
            return QStringLiteral("in-progress");
        case TaskStatus::Closed:
            return QStringLiteral("closed");
        case TaskStatus::Open:
            break;
    }
    return QStringLiteral("open");
}

QString taskPriorityName(TaskPriority priority)
{
    switch (priority)
    {
        case TaskPriority::Lowest:
            return QStringLiteral("lowest");
        case TaskPriority::Low:
            return QStringLiteral("low");
        case TaskPriority::High:
            return QStringLiteral("high");
        case TaskPriority::Highest:
            return QStringLiteral("highest");
        case TaskPriority::Medium:
            break;
    }
    return QStringLiteral("medium");
}

TaskDirectory::TaskDirectory(const QString& name, const QString& path)
{
    if (!isUsableName(name))
    {
        return;
    }

    m_name = name;
    m_path = path;
}

bool TaskDirectory::isValid() const { return !m_path.isEmpty() && QFileInfo(taskFile()).isFile(); }

QString TaskDirectory::name() const { return m_name; }

QString TaskDirectory::path() const { return m_path; }

QString TaskDirectory::taskFile() const
{
    if (m_path.isEmpty())
    {
        return QString();
    }
    return m_path + QStringLiteral("/TASK.md");
}

QString TaskDirectory::assignee() const
{
    return read(taskFile()).fields.value(QStringLiteral("assignee"));
}

QString TaskDirectory::description() const
{
    return read(taskFile()).fields.value(QStringLiteral("description"));
}

TaskStatus TaskDirectory::status() const
{
    const QString named = read(taskFile()).fields.value(QStringLiteral("status")).toLower();

    if (named == QStringLiteral("in-progress"))
    {
        return TaskStatus::InProgress;
    }
    if (named == QStringLiteral("closed"))
    {
        return TaskStatus::Closed;
    }
    return TaskStatus::Open;
}

TaskPriority TaskDirectory::priority() const
{
    const QString named = read(taskFile()).fields.value(QStringLiteral("priority")).toLower();

    if (named == QStringLiteral("lowest"))
    {
        return TaskPriority::Lowest;
    }
    if (named == QStringLiteral("low"))
    {
        return TaskPriority::Low;
    }
    if (named == QStringLiteral("high"))
    {
        return TaskPriority::High;
    }
    if (named == QStringLiteral("highest"))
    {
        return TaskPriority::Highest;
    }
    return TaskPriority::Medium;
}

QString TaskDirectory::prompt() const { return read(taskFile()).body; }
