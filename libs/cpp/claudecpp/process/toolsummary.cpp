#include "toolsummary.h"

#include <QStringList>

static QString textOf(const QJsonObject& input, const QString& key)
{
    return input.value(key).toString().simplified();
}

static QString mainParameter(const QJsonObject& input)
{
    static const QStringList TELLING_KEYS {
        QStringLiteral("command"), QStringLiteral("skill"), QStringLiteral("file_path"),
        QStringLiteral("pattern"), QStringLiteral("url"),   QStringLiteral("query"),
    };

    for (const QString& key : TELLING_KEYS + input.keys())
    {
        const QString text = textOf(input, key);
        if (!text.isEmpty())
        {
            return text;
        }
    }
    return QString();
}

QString toolSummary(const QJsonObject& toolUse, int limit)
{
    const QJsonObject input = toolUse.value(QStringLiteral("input")).toObject();
    const QString parameter = mainParameter(input);
    const QString args = textOf(input, QStringLiteral("args"));

    QString summary = toolUse.value(QStringLiteral("name")).toString();
    if (!parameter.isEmpty())
    {
        summary += QLatin1Char(' ') + parameter;
    }
    if (!args.isEmpty() && args != parameter)
    {
        summary += QStringLiteral(": ") + args;
    }

    if (summary.size() > limit)
    {
        summary = summary.left(limit - 1) + QChar(0x2026);
    }
    return summary;
}
