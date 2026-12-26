#pragma once
#include <QHash>
#include <QObject>
#include <QString>
#include <QTimer>

#include "claudecpp/process/commandrunner.h"

enum class ContainerState
{
    Unknown,
    Missing,
    Stopped,
    Running
};

class ContainerQuery : public QObject
{
    Q_OBJECT

public:
    explicit ContainerQuery(QObject* parent = nullptr);

    void start();
    ContainerState state(const QString& agent) const;

signals:
    void finished();

private:
    void finish(bool answered);

    CommandRunner m_runner;
    QTimer m_timeout;
    QHash<QString, QString> m_states;
    bool m_answered = false;
};
