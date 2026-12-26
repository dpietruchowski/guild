#pragma once
#include <QAbstractListModel>
#include <QDateTime>
#include <QList>
#include <QSet>
#include <QStringList>

#include "guildcore/agent/logevent.h"
#include "guildcore/agent/mailbox.h"

class ConversationModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role
    {
        KindRole = Qt::UserRole + 1,
        AuthorRole,
        PeerRole,
        BodyRole,
        RichTextRole,
        TimeRole,
        StepsRole,
        WaitingRole,
        StartsGroupRole,
        StartsDayRole
    };

    explicit ConversationModel(const QString& agent, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void append(const LogEvent& event);
    void setQueued(const QList<QueuedMessage>& messages);
    void addSentMail(const QString& receiver, const QueuedMessage& message);

private:
    enum class Kind
    {
        Message,
        Mail,
        Steps,
        Failure
    };

    struct Entry
    {
        Kind kind = Kind::Message;
        QString author;
        QString text;
        QDateTime time;
        QStringList steps;
        QString id;
        QString peer;
    };

    static QString kindName(Kind kind);
    static Entry receivedEntry(const QString& sender, const QueuedMessage& message);

    const Entry& entryAt(int row) const;
    bool startsDay(int row) const;
    bool startsGroup(int row) const;

    void appendEntry(const Entry& entry);
    void insertEntry(int row, const Entry& entry);
    void appendStep(const LogEvent& event);
    void removeWaiting(int index);

    QString m_agent;
    QList<Entry> m_entries;
    QList<Entry> m_waiting;
    QSet<QString> m_sentMail;
};
