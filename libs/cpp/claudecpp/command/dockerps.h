#pragma once
#include <QString>
#include <QStringList>

#include "command.h"

class DockerPs : public Command
{
public:
    explicit DockerPs(const QString& namePrefix);

    QString program() const override;
    QStringList arguments() const override;

private:
    QString m_namePrefix;
};
