#include <fcntl.h>
#include <unistd.h>

#include <QCoreApplication>
#include <QSocketNotifier>
#include <cerrno>
#include <csignal>
#include <cstdio>

#include "guildcore/agent/worker.h"

static int signalPipe[2] = { -1, -1 };

static void handleSignal(int)
{
    const int savedErrno = errno;
    const char byte = 1;
    [[maybe_unused]] const ssize_t written = write(signalPipe[1], &byte, 1);
    errno = savedErrno;
}

static bool installSignalHandlers()
{
    if (pipe2(signalPipe, O_CLOEXEC | O_NONBLOCK) != 0)
    {
        return false;
    }

    struct sigaction action = {};
    action.sa_handler = handleSignal;
    action.sa_flags = SA_RESTART;
    sigemptyset(&action.sa_mask);
    return sigaction(SIGTERM, &action, nullptr) == 0 && sigaction(SIGINT, &action, nullptr) == 0;
}

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    const QStringList arguments = app.arguments().mid(1);
    if (arguments.size() < 4)
    {
        fprintf(stderr,
                "usage: guild-worker <mailbox> <sessions directory> <session id> <program> "
                "[args...]\n");
        return 2;
    }

    if (!installSignalHandlers())
    {
        perror("guild-worker: cannot handle signals");
        return 1;
    }

    Worker worker(Mailbox(arguments.at(0)), arguments.at(1), arguments.at(2), arguments.at(3),
                  arguments.mid(4));
    QObject::connect(&worker, &Worker::stopped, &app, &QCoreApplication::quit,
                     Qt::QueuedConnection);

    QSocketNotifier notifier(signalPipe[0], QSocketNotifier::Read);
    QObject::connect(&notifier, &QSocketNotifier::activated, &worker,
                     [&notifier, &worker]()
                     {
                         notifier.setEnabled(false);
                         worker.stop();
                     });

    if (!worker.start())
    {
        fprintf(stderr, "guild-worker: cannot use the mailbox %s\n", qPrintable(arguments.at(0)));
        return 1;
    }
    return app.exec();
}
