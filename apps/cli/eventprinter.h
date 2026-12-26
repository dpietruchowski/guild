#pragma once
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTextStream>

#include "guildcore/guild.h"

class EventPrinter : public QObject
{
    Q_OBJECT

public:
    explicit EventPrinter(bool raw, QObject* parent = nullptr);

    void attach(Guild& guild);
    void ignoreInvalidLines();
    void replay();

    bool isDone() const;
    int exitCode() const;

private:
    void printMessage(const QJsonObject& message);
    void printAssistant(const QJsonObject& message);
    void printResult(const QJsonObject& message);
    void printGuildEvent(const QJsonObject& message);
    void finish(int code);

    QTextStream m_out;
    QTextStream m_error;
    bool m_raw;
    bool m_ignoreInvalidLines = false;
    bool m_replay = false;
    bool m_done = false;
    int m_exitCode = 0;
};
