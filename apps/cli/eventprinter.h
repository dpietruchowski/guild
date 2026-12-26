#pragma once
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTextStream>

#include "guildcore/agent/logevent.h"
#include "guildcore/operation/operation.h"

class EventPrinter : public QObject
{
    Q_OBJECT

public:
    explicit EventPrinter(bool raw, QObject* parent = nullptr);

    void attach(Operation& operation);
    void replay();

    bool isDone() const;
    int exitCode() const;

private:
    void printMessage(const QJsonObject& message);
    void printEvent(const LogEvent& event);
    void printUsage(const TurnUsage& usage);
    void finish(int code);

    QTextStream m_out;
    QTextStream m_error;
    bool m_raw;
    bool m_replay = false;
    bool m_done = false;
    int m_exitCode = 0;
    qint64 m_contextTokens = 0;
};
