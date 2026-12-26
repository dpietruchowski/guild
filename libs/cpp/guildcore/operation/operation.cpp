#include "operation.h"

Operation::Operation(const Workspace& workspace, const QStringList& agents)
    : m_workspace(workspace)
    , m_agents(agents)
{
}

void Operation::start()
{
    for (const QString& agent : m_agents)
    {
        if (!m_workspace.hasAgent(agent))
        {
            emit failed(QStringLiteral("unknown agent: ") + agent);
            return;
        }
    }
    begin();
}
