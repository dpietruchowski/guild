#include <QCoreApplication>
#include <QEventLoop>
#include <QStringList>
#include <QTextStream>

#include "eventprinter.h"
#include "guildcore/agent/statusquery.h"
#include "guildcore/guild.h"

static int usage()
{
    QTextStream error(stderr);
    error << "usage: guild [--json] <command> [arguments]\n"
             "\n"
             "  list                  agents in the workspace\n"
             "  tasks                 every task, highest priority first\n"
             "  status [agent]        who is running, working, and how much is queued\n"
             "  up <agent>            start the agent in the background\n"
             "  down [agent]          stop the agent, or every agent\n"
             "  send <agent> <text>   queue a message and return\n"
             "  run <agent> <text>    queue a message and watch its turn\n"
             "  logs [-f] <agent>     what the agent did, -f to keep watching\n"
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

static int listTasks(const Guild& guild)
{
    QTextStream out(stdout);
    for (const TaskDirectory& task : guild.tasks())
    {
        const QString assignee
            = task.assignee().isEmpty() ? QStringLiteral("unassigned") : task.assignee();

        out << taskStatusName(task.status()).leftJustified(13)
            << taskPriorityName(task.priority()).leftJustified(8) << task.name().leftJustified(24)
            << assignee.leftJustified(12) << task.description() << '\n';
    }
    return 0;
}

static QString stateName(AgentState state)
{
    switch (state)
    {
        case AgentState::Unknown:
            return QStringLiteral("unknown");
        case AgentState::Stopped:
            return QStringLiteral("stopped");
        case AgentState::Idle:
            return QStringLiteral("idle");
        case AgentState::Working:
            return QStringLiteral("working");
    }
    return QString();
}

static int unknownAgent(const QString& agent)
{
    QTextStream(stderr) << "guild: unknown agent: " << agent << '\n';
    return 1;
}

static QList<AgentStatus> queryStatuses(const Guild& guild)
{
    QList<AgentStatus> result;
    QEventLoop loop;
    StatusQuery query(guild.workspace());

    QObject::connect(
        &query, &StatusQuery::finished, &loop,
        [&result, &loop](const QList<AgentStatus>& statuses)
        {
            result = statuses;
            loop.quit();
        },
        Qt::QueuedConnection);

    query.start();
    loop.exec();
    return result;
}

static int showStatus(const Guild& guild, const QStringList& agents)
{
    for (const QString& agent : agents)
    {
        if (!guild.agents().contains(agent))
        {
            return unknownAgent(agent);
        }
    }

    QTextStream out(stdout);
    for (const AgentStatus& status : queryStatuses(guild))
    {
        if (agents.contains(status.name))
        {
            out << status.name.leftJustified(12) << stateName(status.state).leftJustified(9)
                << status.queued << " queued\n";
        }
    }
    return 0;
}

static int sendMessage(const Guild& guild, const QString& agent, const QString& text)
{
    QTextStream error(stderr);
    if (!guild.agents().contains(agent))
    {
        return unknownAgent(agent);
    }
    if (!guild.send(agent, text))
    {
        error << "guild: cannot write to the mailbox of " << agent << '\n';
        return 1;
    }
    for (const AgentStatus& status : queryStatuses(guild))
    {
        if (status.name == agent && status.state == AgentState::Stopped)
        {
            error << agent << " is stopped; the message waits for: guild up " << agent << '\n';
        }
    }
    return 0;
}

static int drive(EventPrinter& printer, const std::unique_ptr<Operation>& operation)
{
    printer.attach(*operation);
    operation->start();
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

    const Guild guild((Workspace::fromEnvironment()));
    EventPrinter printer(raw);

    if (command == QStringLiteral("list"))
    {
        return listAgents(guild);
    }

    if (command == QStringLiteral("tasks"))
    {
        if (!arguments.isEmpty())
        {
            return usage();
        }
        return listTasks(guild);
    }

    if (command == QStringLiteral("up"))
    {
        if (arguments.size() != 1)
        {
            return usage();
        }
        return drive(printer, guild.up(arguments.first()));
    }

    if (command == QStringLiteral("status"))
    {
        if (arguments.size() > 1)
        {
            return usage();
        }
        return showStatus(guild, arguments.isEmpty() ? guild.agents() : arguments);
    }

    if (command == QStringLiteral("down"))
    {
        if (arguments.size() > 1)
        {
            return usage();
        }
        return drive(printer, guild.down(arguments.isEmpty() ? guild.agents() : arguments));
    }

    if (command == QStringLiteral("send"))
    {
        if (arguments.size() < 2)
        {
            return usage();
        }
        const QString agent = arguments.takeFirst();
        return sendMessage(guild, agent, arguments.join(QLatin1Char(' ')));
    }

    if (command == QStringLiteral("logs"))
    {
        const bool follow = arguments.removeAll(QStringLiteral("-f")) > 0;
        if (arguments.size() != 1)
        {
            return usage();
        }
        printer.replay();
        return drive(printer, guild.logs(arguments.first(), follow));
    }

    if (command == QStringLiteral("run"))
    {
        if (arguments.size() < 2)
        {
            return usage();
        }
        const QString agent = arguments.takeFirst();
        return drive(printer, guild.run(agent, arguments.join(QLatin1Char(' '))));
    }

    return usage();
}
