#pragma once
#include <QString>
#include <QStringList>

#include "command.h"

class DockerStart : public Command
{
public:
    explicit DockerStart(const QString& container);

    QString program() const override;
    QStringList arguments() const override;

private:
    QString m_container;
};
