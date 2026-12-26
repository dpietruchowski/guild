#pragma once
#include <QAbstractListModel>
#include <QDateTime>
#include <QList>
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
        BodyRole,
        RichTextRole,
        TimeRole,
        StepsRole,
        PeersRole,
        DetailsRole,
        FailedRole,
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
    bool isAside() const;

private:
    enum class Kind
    {
        Message,
        Steps,
        Failure,
        Aside
    };

    struct Entry
    {
        Kind kind = Kind::Message;
        QString author;
        QString text;
        QDateTime time;
        QStringList steps;
        QString id;
        QStringList peers;
        ConversationModel* details = nullptr;
        bool failed = false;
    };

    static QString kindName(Kind kind);

    const Entry& entryAt(int row) const;
    bool startsDay(int row) const;
    bool startsGroup(int row) const;

    void appendEntry(const Entry& entry);
    void appendStep(const LogEvent& event);
    void openAside(const LogEvent& event);
    void markAsideFailed();
    void notifyLastEntry(const QList<int>& roles);
    void removeWaiting(int index);

    QString m_agent;
    QList<Entry> m_entries;
    QList<Entry> m_waiting;
    ConversationModel* m_turn = this;
};
