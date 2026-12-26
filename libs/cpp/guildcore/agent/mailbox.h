#pragma once
#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

struct QueuedMessage
{
    QString id;
    QString text;
    QDateTime time;
};

QDateTime messageTime(const QString& id);

class Mailbox
{
public:
    explicit Mailbox(const QString& path);

    bool prepare() const;
    QString enqueue(const QString& text) const;

    QString take() const;
    QString text(const QString& id) const;
    bool complete(const QString& id) const;

    int queuedCount() const;
    QList<QueuedMessage> queued() const;
    QString currentMessage() const;
    QStringList unfinished() const;

    QString session() const;
    bool saveSession(const QString& id) const;

    QString inboxPath() const;
    QString logFile() const;
    bool appendLog(const QByteArray& line) const;
    bool closeLastLogLine() const;

private:
    QString workingPath() const;
    QString sessionFile() const;

    QString m_path;
};
