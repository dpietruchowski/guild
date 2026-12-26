#pragma once
#include "claudecpp/process/commandrunner.h"
#include "guildcore/agent/containerquery.h"
#include "operation.h"

class DownOperation : public Operation
{
    Q_OBJECT

public:
    DownOperation(const Workspace& workspace, const QStringList& agents);

protected:
    void begin() override;

private:
    void stopContainers();

    ContainerQuery m_query;
    CommandRunner m_runner;
};
