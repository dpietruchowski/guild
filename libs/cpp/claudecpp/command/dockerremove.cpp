#include "dockerremove.h"

DockerRemove::DockerRemove(const QString& container)
    : m_container(container)
{
}

QString DockerRemove::program() const { return QStringLiteral("docker"); }

QStringList DockerRemove::arguments() const
{
    return { QStringLiteral("rm"), QStringLiteral("--force"), m_container };
}
