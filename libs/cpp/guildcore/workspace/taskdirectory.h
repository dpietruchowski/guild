#pragma once
#include <QString>

enum class TaskStatus
{
    Open,
    Done
};

enum class TaskPriority
{
    Lowest,
    Low,
    Medium,
    High,
    Highest
};

QString taskStatusName(TaskStatus status);
QString taskPriorityName(TaskPriority priority);

class TaskDirectory
{
public:
    TaskDirectory() = default;
    TaskDirectory(const QString& name, const QString& path, TaskStatus status);

    bool isValid() const;

    QString name() const;
    QString path() const;
    TaskStatus status() const;

    QString taskFile() const;
    QString assignee() const;
    QString description() const;
    TaskPriority priority() const;
    QString prompt() const;

private:
    QString m_name;
    QString m_path;
    TaskStatus m_status = TaskStatus::Open;
};
