#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

#include "guildviewmodels/guildviewmodel.h"

int main(int argc, char* argv[])
{
    QGuiApplication application(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("guild-gui"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Guild"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    GuildViewModel guild(Workspace::fromEnvironment());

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
    engine.setInitialProperties({ { QStringLiteral("guild"), QVariant::fromValue(&guild) } });
    engine.load(QUrl(QStringLiteral("qrc:/gui/Main.qml")));

    return QGuiApplication::exec();
}
