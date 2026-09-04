#include <QCoreApplication>
#include <QStringList>
#include <QTextStream>

#include "eventprinter.h"
#include "guildcore/guild.h"

static int usage()
{
    QTextStream error(stderr);
    error << "usage: guild [--json] <command> [arguments]\n"
             "\n"
             "  list                  agents in the workspace\n"
             "  tasks [done]          open tasks, highest priority first\n"
             "  up <agent>            start the agent's container\n"
             "  run <agent> <text>    send one turn to the agent\n"
             "\n"
             "GUILD_HOME selects the workspace, GUILD_IMAGE the container image.\n";
    return 2;
}

static int listAgents(const Guild& guild)
{
    QTextStream out(stdout);
    for (const QString& agent : guild.agents())
    {
        out << agent << '\n';
    }
    return 0;
}

static int listTasks(const Guild& guild, TaskStatus status)
{
    QTextStream out(stdout);
    for (const TaskDirectory& task : guild.tasks(status))
    {
        const QString assignee
            = task.assignee().isEmpty() ? QStringLiteral("unassigned") : task.assignee();

        out << taskPriorityName(task.priority()).leftJustified(8) << task.name().leftJustified(24)
            << assignee.leftJustified(12) << task.description() << '\n';
    }
    return 0;
}

static int drive(EventPrinter& printer)
{
    if (printer.isDone())
    {
        return printer.exitCode();
    }
    return QCoreApplication::exec();
}

int main(int argc, char* argv[])
{
    QCoreApplication application(argc, argv);

    QStringList arguments = QCoreApplication::arguments();
    arguments.removeFirst();

    const bool raw = arguments.removeAll(QStringLiteral("--json")) > 0;
    if (arguments.isEmpty())
    {
        return usage();
    }

    const QString command = arguments.takeFirst();

    Guild guild((Workspace::fromEnvironment()));
    EventPrinter printer(raw);
    printer.attach(guild);

    if (command == QStringLiteral("list"))
    {
        return listAgents(guild);
    }

    if (command == QStringLiteral("tasks"))
    {
        if (arguments.isEmpty())
        {
            return listTasks(guild, TaskStatus::Open);
        }
        if (arguments.size() == 1 && arguments.first() == QStringLiteral("done"))
        {
            return listTasks(guild, TaskStatus::Done);
        }
        return usage();
    }

    if (command == QStringLiteral("up"))
    {
        if (arguments.size() != 1)
        {
            return usage();
        }
        printer.ignoreInvalidLines();
        guild.up(arguments.first());
        return drive(printer);
    }

    if (command == QStringLiteral("run"))
    {
        if (arguments.size() < 2)
        {
            return usage();
        }
        const QString agent = arguments.takeFirst();
        guild.run(agent, arguments.join(QLatin1Char(' ')));
        return drive(printer);
    }

    return usage();
}
