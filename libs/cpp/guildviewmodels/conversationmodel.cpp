#include "conversationmodel.h"

#include <algorithm>
#include <iterator>

#include "guildcore/agent/signature.h"
#include "richtext.h"

static constexpr qint64 GROUP_GAP_SECONDS = 300;

ConversationModel::ConversationModel(const QString& agent, QObject* parent)
    : QAbstractListModel(parent)
    , m_agent(agent)
{
}

int ConversationModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : int(m_entries.size() + m_waiting.size());
}

QVariant ConversationModel::data(const QModelIndex& index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
    {
        return QVariant();
    }

    const Entry& entry = entryAt(index.row());
    switch (role)
    {
        case KindRole:
            return kindName(entry.kind);
        case AuthorRole:
            return entry.author;
        case BodyRole:
            return entry.text;
        case RichTextRole:
            return isUser(entry.author) ? plainToRichText(entry.text)
                                        : markdownToRichText(entry.text);
        case TimeRole:
            return entry.time.toLocalTime();
        case StepsRole:
            return entry.steps;
        case PeersRole:
            return entry.peers;
        case DetailsRole:
            return QVariant::fromValue(entry.details);
        case FailedRole:
            return entry.failed;
        case WaitingRole:
            return index.row() >= m_entries.size();
        case StartsGroupRole:
            return startsGroup(index.row());
        case StartsDayRole:
            return startsDay(index.row());
        default:
            return QVariant();
    }
}

QHash<int, QByteArray> ConversationModel::roleNames() const
{
    return {
        { KindRole, "kind" },
        { AuthorRole, "author" },
        { BodyRole, "body" },
        { RichTextRole, "richText" },
        { TimeRole, "time" },
        { StepsRole, "steps" },
        { PeersRole, "peers" },
        { DetailsRole, "details" },
        { FailedRole, "failed" },
        { WaitingRole, "waiting" },
        { StartsGroupRole, "startsGroup" },
        { StartsDayRole, "startsDay" },
    };
}

void ConversationModel::append(const LogEvent& event)
{
    switch (event.type)
    {
        case LogEvent::Type::TurnStarted:
            for (int i = 0; i < m_waiting.size(); ++i)
            {
                if (m_waiting.at(i).id == event.message)
                {
                    removeWaiting(i);
                    break;
                }
            }
            if (isUser(event.sender))
            {
                m_turn = this;
            }
            else
            {
                openAside(event);
            }
            m_turn->appendEntry({ Kind::Message,
                                  event.sender,
                                  messageBody(event.text),
                                  event.time,
                                  {},
                                  event.message });
            break;
        case LogEvent::Type::Text:
            m_turn->appendEntry({ Kind::Message, m_agent, event.text, event.time });
            break;
        case LogEvent::Type::Tool:
            m_turn->appendStep(event);
            break;
        case LogEvent::Type::TurnFinished:
            if (event.failed)
            {
                m_turn->appendEntry({ Kind::Failure, m_agent, event.text, event.time });
                if (isAside())
                {
                    markAsideFailed();
                }
            }
            break;
        case LogEvent::Type::Context:
        case LogEvent::Type::Result:
            break;
    }
}

void ConversationModel::setQueued(const QList<QueuedMessage>& queued)
{
    QList<QueuedMessage> messages;
    std::copy_if(queued.begin(), queued.end(), std::back_inserter(messages),
                 [](const QueuedMessage& message) { return isUser(messageSender(message.text)); });

    for (int i = int(m_waiting.size()) - 1; i >= 0; --i)
    {
        const QString id = m_waiting.at(i).id;
        const bool stillWaits
            = std::any_of(messages.begin(), messages.end(),
                          [&id](const QueuedMessage& message) { return message.id == id; });
        if (!stillWaits)
        {
            removeWaiting(i);
        }
    }

    for (int i = 0; i < messages.size(); ++i)
    {
        if (i < m_waiting.size() && m_waiting.at(i).id == messages.at(i).id)
        {
            continue;
        }
        const int row = int(m_entries.size()) + i;
        beginInsertRows(QModelIndex(), row, row);
        const QueuedMessage& message = messages.at(i);
        m_waiting.insert(i,
                         { Kind::Message,
                           messageSender(message.text),
                           messageBody(message.text),
                           message.time,
                           {},
                           message.id });
        endInsertRows();
    }
}

bool ConversationModel::isAside() const { return m_turn != this; }

QString ConversationModel::kindName(Kind kind)
{
    switch (kind)
    {
        case Kind::Message:
            return QStringLiteral("message");
        case Kind::Steps:
            return QStringLiteral("steps");
        case Kind::Failure:
            return QStringLiteral("failure");
        case Kind::Aside:
            return QStringLiteral("aside");
    }
    return QString();
}

const ConversationModel::Entry& ConversationModel::entryAt(int row) const
{
    return row < m_entries.size() ? m_entries.at(row) : m_waiting.at(row - m_entries.size());
}

bool ConversationModel::startsDay(int row) const
{
    const QDate day = entryAt(row).time.toLocalTime().date();
    return day.isValid() && (row == 0 || entryAt(row - 1).time.toLocalTime().date() != day);
}

bool ConversationModel::startsGroup(int row) const
{
    if (row == 0 || startsDay(row))
    {
        return true;
    }
    const Entry& entry = entryAt(row);
    const Entry& previous = entryAt(row - 1);
    return entry.author != previous.author || previous.time.secsTo(entry.time) > GROUP_GAP_SECONDS;
}

void ConversationModel::appendEntry(const Entry& entry)
{
    const int row = int(m_entries.size());
    beginInsertRows(QModelIndex(), row, row);
    m_entries.append(entry);
    endInsertRows();

    if (row + 1 < rowCount())
    {
        emit dataChanged(index(row + 1), index(row + 1), { StartsGroupRole, StartsDayRole });
    }
}

void ConversationModel::appendStep(const LogEvent& event)
{
    if (m_entries.isEmpty() || m_entries.last().kind != Kind::Steps)
    {
        appendEntry({ Kind::Steps, m_agent, QString(), event.time, { event.text } });
        return;
    }
    m_entries.last().steps.append(event.text);
    notifyLastEntry({ StepsRole });
}

void ConversationModel::openAside(const LogEvent& event)
{
    const auto day = [](const QDateTime& time) { return time.toLocalTime().date(); };
    if (m_entries.isEmpty() || m_entries.last().kind != Kind::Aside
        || day(m_entries.last().time) != day(event.time))
    {
        Entry aside;
        aside.kind = Kind::Aside;
        aside.time = event.time;
        aside.peers = QStringList { event.sender };
        aside.details = new ConversationModel(m_agent, this);
        appendEntry(aside);
    }
    else
    {
        Entry& aside = m_entries.last();
        aside.time = event.time;
        if (!aside.peers.contains(event.sender))
        {
            aside.peers.append(event.sender);
        }
        notifyLastEntry({ TimeRole, PeersRole });
    }
    m_turn = m_entries.last().details;
}

void ConversationModel::markAsideFailed()
{
    m_entries.last().failed = true;
    notifyLastEntry({ FailedRole });
}

void ConversationModel::notifyLastEntry(const QList<int>& roles)
{
    const QModelIndex last = index(int(m_entries.size()) - 1);
    emit dataChanged(last, last, roles);
}

void ConversationModel::removeWaiting(int waitingIndex)
{
    const int row = int(m_entries.size()) + waitingIndex;
    beginRemoveRows(QModelIndex(), row, row);
    m_waiting.removeAt(waitingIndex);
    endRemoveRows();

    if (row < rowCount())
    {
        emit dataChanged(index(row), index(row), { StartsGroupRole, StartsDayRole });
    }
}
