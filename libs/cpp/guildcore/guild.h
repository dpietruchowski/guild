#pragma once
#include <QString>
#include <QStringList>
#include <memory>

#include "guildcore/agent/mailbox.h"
#include "guildcore/operation/operation.h"
#include "guildcore/workspace/workspace.h"

class Guild
{
public:
    explicit Guild(const Workspace& workspace);

    const Workspace& workspace() const;
    QStringList agents() const;
    QList<TaskDirectory> tasks() const;

    QList<QueuedMessage> queued(const QString& agent) const;
    bool send(const QString& agent, const QString& text) const;

    std::unique_ptr<Operation> up(const QString& agent) const;
    std::unique_ptr<Operation> down(const QStringList& agents) const;
    std::unique_ptr<Operation> run(const QString& agent, const QString& text) const;
    std::unique_ptr<Operation> logs(const QString& agent, bool follow) const;

private:
    Workspace m_workspace;
    QString m_image;
    QString m_sender;
};
