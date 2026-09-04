#include "dockerstart.h"

DockerStart::DockerStart(const QString& container)
    : m_container(container)
{
}

QString DockerStart::program() const { return QStringLiteral("docker"); }

QStringList DockerStart::arguments() const
{
    return QStringList({ QStringLiteral("start"), m_container });
}
