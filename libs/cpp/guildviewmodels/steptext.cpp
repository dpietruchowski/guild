#include "steptext.h"

#include "guildcore/agent/logevent.h"

QString stepText(const LogEvent& event)
{
    return event.receivers.isEmpty()
        ? event.text
        : QStringLiteral("Message to ") + event.receivers.join(QStringLiteral(", "));
}
