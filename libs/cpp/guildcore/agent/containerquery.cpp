#include "containerquery.h"

#include "agentcontainer.h"
#include "claudecpp/command/dockerps.h"

static constexpr int DOCKER_TIMEOUT_MS = 10000;

ContainerQuery::ContainerQuery(QObject* parent)
    : QObject(parent)
{
    m_timeout.setInterval(DOCKER_TIMEOUT_MS);
    m_timeout.setSingleShot(true);

    connect(&m_timeout, &QTimer::timeout, &m_runner, &CommandRunner::kill);
    connect(&m_runner, &CommandRunner::messageReceived, this,
            [this](const QJsonObject& container)
            {
                m_states.insert(container.value(QStringLiteral("name")).toString(),
                                container.value(QStringLiteral("state")).toString());
            });
    connect(&m_runner, &CommandRunner::finished, this,
            [this](int exitCode) { finish(exitCode == 0); });
    connect(&m_runner, &CommandRunner::failed, this, [this]() { finish(false); });
}

void ContainerQuery::start()
{
    if (m_runner.isRunning())
    {
        return;
    }

    m_answered = false;
    m_states.clear();
    m_timeout.start();
    m_runner.start(DockerPs(AgentContainer::nameFor(QString())));
}

ContainerState ContainerQuery::state(const QString& agent) const
{
    if (!m_answered)
    {
        return ContainerState::Unknown;
    }

    const auto state = m_states.constFind(AgentContainer::nameFor(agent));
    if (state == m_states.constEnd())
    {
        return ContainerState::Missing;
    }
    return *state == QStringLiteral("running") ? ContainerState::Running : ContainerState::Stopped;
}

void ContainerQuery::finish(bool answered)
{
    m_timeout.stop();
    m_answered = answered;
    emit finished();
}
