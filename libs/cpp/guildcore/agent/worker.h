#pragma once
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

#include "claudecpp/process/commandrunner.h"
#include "mailbox.h"

class Worker : public QObject
{
    Q_OBJECT

public:
    Worker(const Mailbox& mailbox, const QString& sessionsPath, const QString& firstSession,
           const QString& program, const QStringList& arguments, QObject* parent = nullptr);

    bool start();
    void stop();

signals:
    void stopped();

private:
    void takeNext();
    void startClaude();
    void handleMessage(const QJsonObject& message);
    void handleExit(int exitCode, const QString& reason);
    void followSession(const QString& session);
    void completeTurn(int exitCode, const QString& error);

    void logStarted(const QString& id, const QString& text) const;
    void logFinished(const QString& id, int exitCode, const QString& error) const;
    void appendLog(const QByteArray& line) const;

    Mailbox m_mailbox;
    QString m_sessionsPath;
    QString m_session;
    QString m_program;
    QStringList m_arguments;

    CommandRunner m_runner;
    QTimer m_poll;
    QTimer m_killTimer;
    QString m_current;
    QString m_currentUuid;
    bool m_claudeStarted = false;
    bool m_stopping = false;
};
