#include "appearance.h"

static const QString DARK_KEY = QStringLiteral("dark");

Appearance::Appearance(const QString& settingsFile)
    : m_settings(settingsFile, QSettings::IniFormat)
{
}

bool Appearance::dark() const { return m_settings.value(DARK_KEY, false).toBool(); }

void Appearance::setDark(bool dark)
{
    if (dark == this->dark())
    {
        return;
    }
    m_settings.setValue(DARK_KEY, dark);
    emit darkChanged();
}
