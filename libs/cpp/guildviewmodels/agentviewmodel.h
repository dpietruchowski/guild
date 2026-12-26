#pragma once
#include <QDateTime>
#include <QMap>
#include <QObject>
#include <QString>
#include <memory>

#include "conversationmodel.h"
#include "guildcore/agent/statusquery.h"
#include "guildcore/guild.h"

class AgentViewModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name CONSTANT)
    Q_PROPERTY(QString state READ state NOTIFY statusChanged)
    Q_PROPERTY(int queued READ queued NOTIFY statusChanged)
    Q_PROPERTY(bool busy READ isBusy NOTIFY statusChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(int unread READ unread NOTIFY unreadChanged)
    Q_PROPERTY(QString draft READ draft WRITE setDraft NOTIFY draftChanged)
    Q_PROPERTY(QString lastStep READ lastStep NOTIFY activityChanged)
    Q_PROPERTY(QDateTime turnStarted READ turnStarted NOTIFY activityChanged)
    Q_PROPERTY(double contextTokens READ contextTokens NOTIFY contextChanged)
    Q_PROPERTY(double contextWindow READ contextWindow NOTIFY contextChanged)
    Q_PROPERTY(double contextPercent READ contextPercent NOTIFY contextChanged)
    Q_PROPERTY(ConversationModel* conversation READ conversation CONSTANT)

public:
    AgentViewModel(const Guild& guild, const QString& name, QObject* parent = nullptr);

    QString name() const;
    QString state() const;
    int queued() const;
    bool isBusy() const;
    QString error() const;
    int unread() const;
    QString draft() const;
    QString lastStep() const;
    QDateTime turnStarted() const;
    double contextTokens() const;
    double contextWindow() const;
    double contextPercent() const;
    ConversationModel* conversation();
    QList<QueuedMessage> receivedMail() const;

    void setDraft(const QString& draft);
    void setViewed(bool viewed);
    void applyStatus(const AgentStatus& status);

    Q_INVOKABLE bool send(const QString& text);
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void dismissError();

signals:
    void statusChanged();
    void errorChanged();
    void unreadChanged();
    void draftChanged();
    void activityChanged();
    void contextChanged();
    void statusOutdated();
    void mailReceived(const QueuedMessage& message);

private:
    void receive(const LogEvent& event);
    void refreshQueue();
    void collectMail(const QueuedMessage& message);
    void launch(std::unique_ptr<Operation> operation, const QString& transition);
    void settle(const QString& error);
    void setError(const QString& error);

    const Guild& m_guild;
    ConversationModel m_conversation;
    std::unique_ptr<Operation> m_log;
    QMap<QString, QueuedMessage> m_receivedMail;
    AgentStatus m_status;
    QString m_transition;
    bool m_operating = false;
    QString m_error;
    QString m_draft;
    QString m_lastStep;
    QDateTime m_turnStarted;
    qint64 m_turnContext = 0;
    qint64 m_contextTokens = 0;
    TurnUsage m_usage;
    int m_unread = 0;
    bool m_viewed = false;
    bool m_replaying = true;
};
