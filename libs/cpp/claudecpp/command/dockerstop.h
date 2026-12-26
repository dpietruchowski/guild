#pragma once
#include <QString>
#include <QStringList>

#include "command.h"

class DockerStop : public Command
{
public:
    explicit DockerStop(const QStringList& containers);

    QString program() const override;
    QStringList arguments() const override;

private:
    QStringList m_containers;
};
