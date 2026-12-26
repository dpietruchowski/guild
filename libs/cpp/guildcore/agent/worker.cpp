#include "worker.h"

#include <QDateTime>
#include <QFileInfo>
#include <QJsonDocument>
#include <QUuid>

#include "signature.h"

static constexpr int POLL_INTERVAL_MS = 300;
static constexpr int KILL_DELAY_MS = 5000;
static constexpr int ERROR_LIMIT = 4000;
static constexpr int EXIT_FAILURE_CODE = 1;
static constexpr int EXIT_NOT_STARTED = 127;
static constexpr int EXIT_TERMINATED = 143;

class ClaudeCommand : public Command
{
public:
    ClaudeCommand(const QString& program, const QStringList& arguments)
        : m_program(program)
        , m_arguments(arguments)
    {
    }

    QString program() const override { return m_program; }
    QStringList arguments() const override { return m_arguments; }

private:
    QString m_program;
    QStringList m_arguments;
};

static QJsonObject guildEvent(const QString& name, const QString& id)
{
    return QJsonObject {
        { QStringLiteral("type"), QStringLiteral("guild") },
        { QStringLiteral("event"), name },
        { QStringLiteral("message"), id },
        { QStringLiteral("time"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs) },
    };
}

static QJsonObject userMessage(const QString& uuid, const QString& text)
{
    return QJsonObject {
        { QStringLiteral("type"), QStringLiteral("user") },
        { QStringLiteral("uuid"), uuid },
        { QStringLiteral("message"),
          QJsonObject {
              { QStringLiteral("role"), QStringLiteral("user") },
              { QStringLiteral("content"), text },
          } },
    };
}

static QByteArray toLine(const QJsonObject& object)
{
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

Worker::Worker(const Mailbox& mailbox, const QString& sessionsPath, const QString& firstSession,
               const QString& program, const QStringList& arguments, QObject* parent)
    : QObject(parent)
    , m_mailbox(mailbox)
    , m_sessionsPath(sessionsPath)
    , m_session(firstSession)
    , m_program(program)
    , m_arguments(arguments)
{
    m_poll.setInterval(POLL_INTERVAL_MS);
    m_killTimer.setInterval(KILL_DELAY_MS);
    m_killTimer.setSingleShot(true);

    connect(&m_poll, &QTimer::timeout, this, &Worker::takeNext);
    connect(&m_killTimer, &QTimer::timeout, &m_runner, &CommandRunner::kill);
    connect(&m_runner, &CommandRunner::started, this, [this]() { m_claudeStarted = true; });
    connect(&m_runner, &CommandRunner::messageReceived, this, &Worker::handleMessage);
    connect(&m_runner, &CommandRunner::invalidLineReceived, this,
            [this](const QString& line) { appendLog(line.toUtf8()); });
    connect(&m_runner, &CommandRunner::finished, this,
            [this](int exitCode)
            {
                handleExit(exitCode == 0 ? EXIT_FAILURE_CODE : exitCode,
                           QStringLiteral("claude exited during this turn"));
            });
    connect(&m_runner, &CommandRunner::failed, this, [this](const QString& reason)
            { handleExit(m_claudeStarted ? EXIT_FAILURE_CODE : EXIT_NOT_STARTED, reason); });
}

bool Worker::start()
{
    if (!m_mailbox.prepare() || !m_mailbox.closeLastLogLine())
    {
        return false;
    }

    const QString saved = m_mailbox.session();
    if (!saved.isEmpty())
    {
        m_session = saved;
    }

    for (const QString& id : m_mailbox.unfinished())
    {
        logFinished(id, EXIT_FAILURE_CODE,
                    QStringLiteral("interrupted: the agent died during this turn"));
        m_mailbox.complete(id);
    }

    m_poll.start();
    takeNext();
    return true;
}

void Worker::stop()
{
    if (m_stopping)
    {
        return;
    }
    m_stopping = true;
    m_poll.stop();

    if (!m_runner.isRunning())
    {
        emit stopped();
        return;
    }
    m_killTimer.start();
    m_runner.cancel();
}

void Worker::takeNext()
{
    if (m_stopping || !m_current.isEmpty())
    {
        return;
    }

    m_current = m_mailbox.take();
    if (m_current.isEmpty())
    {
        return;
    }

    const QString text = m_mailbox.text(m_current);
    m_currentUuid = QUuid::createUuid().toString(QUuid::WithoutBraces);
    logStarted(m_current, text);

    if (!m_runner.isRunning())
    {
        startClaude();
    }
    if (m_runner.isRunning())
    {
        m_runner.writeInput(QString::fromUtf8(toLine(userMessage(m_currentUuid, text)))
                            + QLatin1Char('\n'));
    }
}

void Worker::startClaude()
{
    const QString transcript
        = m_sessionsPath + QLatin1Char('/') + m_session + QStringLiteral(".jsonl");
    const QString sessionOption = QFileInfo::exists(transcript) ? QStringLiteral("--resume")
                                                                : QStringLiteral("--session-id");
    m_claudeStarted = false;
    m_runner.start(
        ClaudeCommand(m_program, m_arguments + QStringList { sessionOption, m_session }));
}

void Worker::handleMessage(const QJsonObject& message)
{
    appendLog(toLine(message));

    const QString type = message.value(QStringLiteral("type")).toString();
    if (type == QStringLiteral("system")
        && message.value(QStringLiteral("subtype")).toString() == QStringLiteral("init"))
    {
        followSession(message.value(QStringLiteral("session_id")).toString());
        return;
    }

    if (type != QStringLiteral("result") || m_current.isEmpty()
        || message.value(QStringLiteral("user_message_uuid")).toString() != m_currentUuid)
    {
        return;
    }

    if (!message.value(QStringLiteral("is_error")).toBool())
    {
        completeTurn(0, QString());
        return;
    }
    const QString error = message.value(QStringLiteral("result")).toString();
    completeTurn(EXIT_FAILURE_CODE,
                 error.isEmpty() ? message.value(QStringLiteral("subtype")).toString() : error);
}

void Worker::handleExit(int exitCode, const QString& reason)
{
    m_killTimer.stop();

    if (m_stopping)
    {
        completeTurn(EXIT_TERMINATED, QStringLiteral("interrupted: the agent was stopped"));
        emit stopped();
        return;
    }

    const QString details = m_runner.standardError().trimmed();
    const QString error = details.isEmpty() ? reason : reason + QStringLiteral(": ") + details;
    if (m_current.isEmpty())
    {
        qWarning("claude exited while idle: %s", qPrintable(error));
        return;
    }
    completeTurn(exitCode, error);
}

void Worker::followSession(const QString& session)
{
    if (session.isEmpty() || session == m_session)
    {
        return;
    }

    m_session = session;
    if (!m_mailbox.saveSession(session))
    {
        qWarning("cannot save the session id; a restart returns to the previous conversation");
    }
}

void Worker::completeTurn(int exitCode, const QString& error)
{
    if (m_current.isEmpty())
    {
        return;
    }

    logFinished(m_current, exitCode, error.right(ERROR_LIMIT));
    m_mailbox.complete(m_current);
    m_current.clear();
    m_currentUuid.clear();
    QMetaObject::invokeMethod(this, &Worker::takeNext, Qt::QueuedConnection);
}

void Worker::logStarted(const QString& id, const QString& text) const
{
    QJsonObject event = guildEvent(QStringLiteral("started"), id);
    event.insert(QStringLiteral("from"), messageSender(text));
    event.insert(QStringLiteral("text"), text);
    appendLog(toLine(event));
}

void Worker::logFinished(const QString& id, int exitCode, const QString& error) const
{
    QJsonObject event = guildEvent(QStringLiteral("finished"), id);
    event.insert(QStringLiteral("exitCode"), exitCode);
    if (!error.isEmpty())
    {
        event.insert(QStringLiteral("error"), error);
    }
    appendLog(toLine(event));
}

void Worker::appendLog(const QByteArray& line) const
{
    if (!m_mailbox.appendLog(line))
    {
        qWarning("cannot write to %s", qPrintable(m_mailbox.logFile()));
    }
}
