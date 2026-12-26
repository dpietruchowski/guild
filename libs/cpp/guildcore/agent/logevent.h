#pragma once
#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

struct TurnUsage
{
    int steps = 0;
    double seconds = 0.0;
    qint64 input = 0;
    qint64 cacheWritten = 0;
    qint64 cacheRead = 0;
    qint64 output = 0;
    qint64 contextWindow = 0;

    double contextPercent(qint64 contextTokens) const;
};

struct LogEvent
{
    enum class Type
    {
        TurnStarted,
        Context,
        Text,
        Tool,
        Result,
        TurnFinished
    };

    Type type = Type::Text;
    QString text;
    QString message;
    QString sender;
    QStringList receivers;
    QDateTime time;
    qint64 contextTokens = 0;
    TurnUsage usage;
    bool failed = false;
};

QList<LogEvent> logEvents(const QJsonObject& message);
