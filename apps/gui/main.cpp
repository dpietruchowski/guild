#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>

#include "guildviewmodels/appearance.h"
#include "guildviewmodels/guildviewmodel.h"

int main(int argc, char* argv[])
{
    QGuiApplication application(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("guild-gui"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Guild"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    GuildViewModel guild(Workspace::fromEnvironment());
    Appearance appearance(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)
                          + QStringLiteral("/settings.ini"));

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreated, &application,
        [](QObject* object)
        {
            if (!object)
            {
                QCoreApplication::exit(1);
            }
        },
        Qt::QueuedConnection);
    engine.setInitialProperties(
        { { QStringLiteral("guild"), QVariant::fromValue(&guild) },
          { QStringLiteral("appearance"), QVariant::fromValue(&appearance) } });
    engine.load(QUrl(QStringLiteral("qrc:/gui/Main.qml")));

    return QGuiApplication::exec();
}
