#include "mailbox.h"

#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QUuid>

static const QString TIME_FORMAT = QStringLiteral("yyyyMMdd'T'HHmmsszzz");

static QStringList messagesIn(const QString& directory)
{
    return QDir(directory).entryList(QDir::Files, QDir::Name);
}

QDateTime messageTime(const QString& id)
{
    QDateTime time = QDateTime::fromString(id.section(QLatin1Char('-'), 0, 0), TIME_FORMAT);
    time.setTimeSpec(Qt::UTC);
    return time;
}

Mailbox::Mailbox(const QString& path)
    : m_path(path)
{
}

bool Mailbox::prepare() const { return QDir().mkpath(inboxPath()) && QDir().mkpath(workingPath()); }

QString Mailbox::enqueue(const QString& text) const
{
    if (!QDir().mkpath(inboxPath()))
    {
        return QString();
    }

    const QString id = QDateTime::currentDateTimeUtc().toString(TIME_FORMAT) + QLatin1Char('-')
        + QUuid::createUuid().toString(QUuid::Id128).left(8);
    const QString draft = inboxPath() + QStringLiteral("/.") + id;

    QFile file(draft);
    if (!file.open(QIODevice::WriteOnly))
    {
        return QString();
    }

    const QByteArray data = text.toUtf8();
    const bool written = file.write(data) == data.size() && file.flush();
    file.close();

    if (!written || !QFile::rename(draft, inboxPath() + QLatin1Char('/') + id))
    {
        QFile::remove(draft);
        return QString();
    }
    return id;
}

QString Mailbox::take() const
{
    const QStringList messages = messagesIn(inboxPath());
    if (messages.isEmpty())
    {
        return QString();
    }

    const QString id = messages.first();
    const bool moved
        = QFile::rename(inboxPath() + QLatin1Char('/') + id, workingPath() + QLatin1Char('/') + id);
    return moved ? id : QString();
}

QString Mailbox::text(const QString& id) const
{
    QFile file(workingPath() + QLatin1Char('/') + id);
    if (!file.open(QIODevice::ReadOnly))
    {
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

bool Mailbox::complete(const QString& id) const
{
    return QFile::remove(workingPath() + QLatin1Char('/') + id);
}

int Mailbox::queuedCount() const { return messagesIn(inboxPath()).size(); }

QList<QueuedMessage> Mailbox::queued() const
{
    QList<QueuedMessage> messages;
    for (const QString& id : messagesIn(inboxPath()))
    {
        QFile file(inboxPath() + QLatin1Char('/') + id);
        if (!file.open(QIODevice::ReadOnly))
        {
            continue;
        }
        messages.append({ id, QString::fromUtf8(file.readAll()), messageTime(id) });
    }
    return messages;
}

QString Mailbox::currentMessage() const
{
    const QStringList messages = unfinished();
    return messages.isEmpty() ? QString() : messages.first();
}

QStringList Mailbox::unfinished() const { return messagesIn(workingPath()); }

QString Mailbox::session() const
{
    QFile file(sessionFile());
    if (!file.open(QIODevice::ReadOnly))
    {
        return QString();
    }
    return QString::fromUtf8(file.readAll()).trimmed();
}

bool Mailbox::saveSession(const QString& id) const
{
    QSaveFile file(sessionFile());
    return file.open(QIODevice::WriteOnly) && file.write(id.toUtf8() + '\n') > 0 && file.commit();
}

QString Mailbox::logFile() const { return m_path + QStringLiteral("/log.jsonl"); }

bool Mailbox::appendLog(const QByteArray& line) const
{
    QFile file(logFile());
    const QByteArray data = line + '\n';
    return file.open(QIODevice::WriteOnly | QIODevice::Append) && file.write(data) == data.size()
        && file.flush();
}

bool Mailbox::closeLastLogLine() const
{
    QFile file(logFile());
    if (!file.exists())
    {
        return true;
    }
    if (!file.open(QIODevice::ReadWrite))
    {
        return false;
    }
    if (file.size() == 0)
    {
        return true;
    }

    char last = '\0';
    if (!file.seek(file.size() - 1) || !file.getChar(&last))
    {
        return false;
    }
    if (last == '\n')
    {
        return true;
    }
    return file.seek(file.size()) && file.write("\n") == 1;
}

QString Mailbox::inboxPath() const { return m_path + QStringLiteral("/inbox"); }

QString Mailbox::sessionFile() const { return m_path + QStringLiteral("/session"); }

QString Mailbox::workingPath() const { return m_path + QStringLiteral("/working"); }
