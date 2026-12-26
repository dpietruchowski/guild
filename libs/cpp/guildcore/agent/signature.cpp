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

static QRegularExpressionMatch matchHeader(const QString& text)
{
    static const QRegularExpression header(
        QStringLiteral("^\\[from: ([^\\],\\n]+)[^\\]\\n]*\\]\\n\\n?"));
    return header.match(text);
}

QString messageSender(const QString& text)
{
    const QRegularExpressionMatch match = matchHeader(text);
    return match.hasMatch() ? match.captured(1) : USER;
}

QString messageBody(const QString& text) { return text.mid(matchHeader(text).capturedLength()); }

bool isUser(const QString& sender) { return sender == USER; }
