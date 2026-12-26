#pragma once
#include <QObject>
#include <QSettings>

class Appearance : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool dark READ dark WRITE setDark NOTIFY darkChanged)

public:
    explicit Appearance(const QString& settingsFile);

    bool dark() const;
    void setDark(bool dark);

signals:
    void darkChanged();

private:
    QSettings m_settings;
};
