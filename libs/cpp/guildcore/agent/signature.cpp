#include "signature.h"

#include <QRegularExpression>

static const QString USER = QStringLiteral("user");

QString signMessage(const QString& sender, const QString& text)
{
    if (sender.isEmpty())
    {
        return text;
    }
    return QStringLiteral("[from: ") + sender + QStringLiteral("]\n\n") + text;
}

QString messageSender(const QString& text)
{
    static const QRegularExpression header(
        QStringLiteral("^\\[from: ([^\\],\\n]+)[^\\]\\n]*\\]\\n"));
    const QRegularExpressionMatch match = header.match(text);
    return match.hasMatch() ? match.captured(1) : USER;
}
