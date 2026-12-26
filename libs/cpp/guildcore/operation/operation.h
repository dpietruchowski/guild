#pragma once
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>

#include "guildcore/workspace/workspace.h"

class Operation : public QObject
{
    Q_OBJECT

public:
    Operation(const Workspace& workspace, const QStringList& agents);

    void start();

signals:
    void messageReceived(const QJsonObject& message);
    void invalidLineReceived(const QString& line);
    void finished(int exitCode, const QString& error);
    void failed(const QString& reason);

protected:
    virtual void begin() = 0;

    const Workspace m_workspace;
    const QStringList m_agents;
};
