#include "dockerstop.h"

DockerStop::DockerStop(const QStringList& containers)
    : m_containers(containers)
{
}

QString DockerStop::program() const { return QStringLiteral("docker"); }

QStringList DockerStop::arguments() const
{
    return QStringList({ QStringLiteral("stop") }) + m_containers;
}
