#pragma once
#include <QFile>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTimer>

#include "claudecpp/process/streamjsonparser.h"

class LogFollower : public QObject
{
    Q_OBJECT

public:
    explicit LogFollower(QObject* parent = nullptr);

    void open(const QString& path, qint64 offset = 0);
    void follow();
    void read();
    void stop();
    bool isOpen() const;

signals:
    void messageReceived(const QJsonObject& message);
    void invalidLineReceived(const QString& line);

private:
    QString m_path;
    qint64 m_offset = 0;
    bool m_open = false;
    QTimer m_timer;
    StreamJsonParser m_parser;
};
