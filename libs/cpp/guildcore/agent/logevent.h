#pragma once
#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QString>

struct TurnUsage
{
    int steps = 0;
    double seconds = 0.0;
    qint64 input = 0;
    qint64 cacheWritten = 0;
    qint64 cacheRead = 0;
    qint64 output = 0;
    qint64 contextWindow = 0;

    qint64 contextTokens() const;
    double contextPercent() const;
};

struct LogEvent
{
    enum class Type
    {
        TurnStarted,
        Text,
        Tool,
        Result,
        TurnFinished
    };

    Type type = Type::Text;
    QString text;
    QString sender;
    QDateTime time;
    TurnUsage usage;
    bool failed = false;
};

QList<LogEvent> logEvents(const QJsonObject& message);
