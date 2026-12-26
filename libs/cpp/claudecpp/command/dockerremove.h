#pragma once
#include <QString>
#include <QStringList>

#include "command.h"

class DockerRemove : public Command
{
public:
    explicit DockerRemove(const QString& container);

    QString program() const override;
    QStringList arguments() const override;

private:
    QString m_container;
};
