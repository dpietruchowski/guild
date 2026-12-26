#include "dockerps.h"

DockerPs::DockerPs(const QString& namePrefix)
    : m_namePrefix(namePrefix)
{
}

QString DockerPs::program() const { return QStringLiteral("docker"); }

QStringList DockerPs::arguments() const
{
    return { QStringLiteral("ps"),
             QStringLiteral("--all"),
             QStringLiteral("--filter"),
             QStringLiteral("name=^") + m_namePrefix,
             QStringLiteral("--format"),
             QStringLiteral(R"({"name":{{json .Names}},"state":{{json .State}}})") };
}
