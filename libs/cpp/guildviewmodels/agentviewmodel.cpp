#include "agentviewmodel.h"

#include "guildcore/agent/signature.h"

AgentViewModel::AgentViewModel(const Guild& guild, const QString& name, QObject* parent)
    : QObject(parent)
    , m_guild(guild)
    , m_conversation(name)
    , m_log(guild.logs(name, true))
{
    m_status.name = name;

    connect(m_log.get(), &Operation::messageReceived, this,
            [this](const QJsonObject& message)
            {
                for (const LogEvent& event : logEvents(message))
                {
                    receive(event);
                }
            });
    connect(m_log.get(), &Operation::failed, this, &AgentViewModel::setError);

    m_log->start();
    refreshQueue();
    m_replaying = false;
}

QString AgentViewModel::name() const { return m_status.name; }

QString AgentViewModel::state() const
{
    return m_transition.isEmpty() ? agentStateName(m_status.state) : m_transition;
}

int AgentViewModel::queued() const { return m_status.queued; }

bool AgentViewModel::isBusy() const { return !m_transition.isEmpty(); }

QString AgentViewModel::error() const { return m_error; }

int AgentViewModel::unread() const { return m_unread; }

QString AgentViewModel::draft() const { return m_draft; }

QString AgentViewModel::lastStep() const { return m_lastStep; }

QDateTime AgentViewModel::turnStarted() const { return m_turnStarted; }

double AgentViewModel::contextTokens() const { return double(m_contextTokens); }

double AgentViewModel::contextWindow() const { return double(m_usage.contextWindow); }

double AgentViewModel::contextPercent() const { return m_usage.contextPercent(m_contextTokens); }

ConversationModel* AgentViewModel::conversation() { return &m_conversation; }

QList<QueuedMessage> AgentViewModel::receivedMail() const { return m_receivedMail.values(); }

void AgentViewModel::setDraft(const QString& draft)
{
    if (m_draft != draft)
    {
        m_draft = draft;
        emit draftChanged();
    }
}

void AgentViewModel::setViewed(bool viewed)
{
    m_viewed = viewed;
    if (viewed && m_unread > 0)
    {
        m_unread = 0;
        emit unreadChanged();
    }
}

void AgentViewModel::applyStatus(const AgentStatus& status)
{
    refreshQueue();

    const bool settled = !m_operating && !m_transition.isEmpty();
    if (settled || m_status.state != status.state || m_status.queued != status.queued)
    {
        if (!m_operating)
        {
            m_transition.clear();
        }
        m_status = status;
        emit statusChanged();
    }
}

bool AgentViewModel::send(const QString& text)
{
    const QString message = text.trimmed();
    if (message.isEmpty())
    {
        return false;
    }
    if (!m_guild.send(name(), message))
    {
        setError(QStringLiteral("cannot write to the mailbox of ") + name());
        return false;
    }

    setError(QString());
    refreshQueue();
    emit statusOutdated();
    return true;
}

void AgentViewModel::start() { launch(m_guild.up(name()), QStringLiteral("starting")); }

void AgentViewModel::stop() { launch(m_guild.down({ name() }), QStringLiteral("stopping")); }

void AgentViewModel::dismissError() { setError(QString()); }

void AgentViewModel::receive(const LogEvent& event)
{
    m_conversation.append(event);

    switch (event.type)
    {
        case LogEvent::Type::TurnStarted:
            if (!isUser(event.sender))
            {
                const QDateTime sent = messageTime(event.message);
                collectMail({ event.message, signMessage(event.sender, messageBody(event.text)),
                              sent.isValid() ? sent : event.time });
            }
            m_turnContext = 0;
            m_turnStarted = event.time;
            m_lastStep.clear();
            emit activityChanged();
            break;
        case LogEvent::Type::Context:
            m_turnContext = event.contextTokens;
            m_contextTokens = event.contextTokens;
            emit contextChanged();
            break;
        case LogEvent::Type::Text:
            if (!m_replaying && !m_viewed)
            {
                ++m_unread;
                emit unreadChanged();
            }
            break;
        case LogEvent::Type::Tool:
            m_lastStep = event.text;
            emit activityChanged();
            break;
        case LogEvent::Type::Result:
            m_usage = event.usage;
            m_contextTokens = m_turnContext;
            emit contextChanged();
            break;
        case LogEvent::Type::TurnFinished:
            break;
    }

    const bool turnChanged
        = event.type == LogEvent::Type::TurnStarted || event.type == LogEvent::Type::TurnFinished;
    if (turnChanged && !m_replaying)
    {
        emit statusOutdated();
    }
}

void AgentViewModel::refreshQueue()
{
    const QList<QueuedMessage> messages = m_guild.queued(name());
    m_conversation.setQueued(messages);
    for (const QueuedMessage& message : messages)
    {
        if (!isUser(messageSender(message.text)))
        {
            collectMail(message);
        }
    }
}

void AgentViewModel::collectMail(const QueuedMessage& message)
{
    if (!m_receivedMail.contains(message.id))
    {
        m_receivedMail.insert(message.id, message);
        emit mailReceived(message);
    }
}

void AgentViewModel::launch(std::unique_ptr<Operation> operation, const QString& transition)
{
    if (isBusy())
    {
        return;
    }

    m_operating = true;
    m_transition = transition;
    setError(QString());
    emit statusChanged();

    Operation* running = operation.release();
    running->setParent(this);
    connect(running, &Operation::finished, this,
            [this, running](int exitCode, const QString& error)
            {
                running->deleteLater();
                const QString reason = error.trimmed();
                settle(exitCode == 0 ? QString()
                           : reason.isEmpty()
                           ? QStringLiteral("docker failed with exit code %1").arg(exitCode)
                           : reason);
            });
    connect(running, &Operation::failed, this,
            [this, running](const QString& reason)
            {
                running->deleteLater();
                settle(reason);
            });
    running->start();
}

void AgentViewModel::settle(const QString& error)
{
    m_operating = false;
    setError(error);
    emit statusOutdated();
}

void AgentViewModel::setError(const QString& error)
{
    if (m_error != error)
    {
        m_error = error;
        emit errorChanged();
    }
}
