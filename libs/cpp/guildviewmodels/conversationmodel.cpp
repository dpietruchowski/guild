#include "conversationmodel.h"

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
        case PeerRole:
            return entry.peer;
        case BodyRole:
            return entry.text;
        case RichTextRole:
            return isUser(entry.author) ? plainToRichText(entry.text)
                                        : markdownToRichText(entry.text);
        case TimeRole:
            return entry.time.toLocalTime();
        case StepsRole:
            return entry.steps;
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
        { PeerRole, "peer" },
        { BodyRole, "body" },
        { RichTextRole, "richText" },
        { TimeRole, "time" },
        { StepsRole, "steps" },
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
            appendEntry(receivedEntry(event.sender, { event.message, event.text, event.time }));
            break;
        case LogEvent::Type::Text:
            appendEntry({ Kind::Message, m_agent, event.text, event.time, {}, {}, {} });
            break;
        case LogEvent::Type::Tool:
            appendStep(event);
            break;
        case LogEvent::Type::TurnFinished:
            if (event.failed)
            {
                appendEntry({ Kind::Failure, m_agent, event.text, event.time, {}, {}, {} });
            }
            break;
        case LogEvent::Type::Context:
        case LogEvent::Type::Result:
            break;
    }
}

void ConversationModel::setQueued(const QList<QueuedMessage>& messages)
{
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
        m_waiting.insert(i, receivedEntry(messageSender(messages.at(i).text), messages.at(i)));
        endInsertRows();
    }
}

void ConversationModel::addSentMail(const QString& receiver, const QueuedMessage& message)
{
    if (m_sentMail.contains(message.id))
    {
        return;
    }
    m_sentMail.insert(message.id);

    int row = int(m_entries.size());
    for (int i = row - 1; i >= 0; --i)
    {
        const QDateTime time = m_entries.at(i).time;
        if (time.isValid() && time <= message.time)
        {
            break;
        }
        if (time.isValid())
        {
            row = i;
        }
    }
    insertEntry(
        row,
        { Kind::Mail, m_agent, messageBody(message.text), message.time, {}, message.id, receiver });
}

QString ConversationModel::kindName(Kind kind)
{
    switch (kind)
    {
        case Kind::Message:
            return QStringLiteral("message");
        case Kind::Mail:
            return QStringLiteral("mail");
        case Kind::Steps:
            return QStringLiteral("steps");
        case Kind::Failure:
            return QStringLiteral("failure");
    }
    return QString();
}

ConversationModel::Entry ConversationModel::receivedEntry(const QString& sender,
                                                          const QueuedMessage& message)
{
    const bool written = isUser(sender);
    return { written ? Kind::Message : Kind::Mail,
             sender,
             messageBody(message.text),
             message.time,
             {},
             message.id,
             written ? QString() : sender };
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
    insertEntry(int(m_entries.size()), entry);
}

void ConversationModel::insertEntry(int row, const Entry& entry)
{
    beginInsertRows(QModelIndex(), row, row);
    m_entries.insert(row, entry);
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
        appendEntry({ Kind::Steps, m_agent, QString(), event.time, { event.text }, {}, {} });
        return;
    }
    m_entries.last().steps.append(event.text);
    const QModelIndex last = index(int(m_entries.size()) - 1);
    emit dataChanged(last, last, { StepsRole });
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
