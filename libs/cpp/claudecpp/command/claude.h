#pragma once
#include <QString>
#include <QStringList>
#include <optional>

#include "command.h"

enum class OutputFormat
{
    Text,
    Json,
    StreamJson
};

enum class InputFormat
{
    Text,
    StreamJson
};

enum class PermissionMode
{
    AcceptEdits,
    Auto,
    BypassPermissions,
    Manual,
    DontAsk,
    Plan
};

class Claude : public Command
{
public:
    Claude& print();
    Claude& verbose();
    Claude& model(const QString& name);
    Claude& outputFormat(OutputFormat format);
    Claude& inputFormat(InputFormat format);
    Claude& systemPrompt(const QString& prompt);
    Claude& appendSystemPrompt(const QString& prompt);
    Claude& settingSources(const QStringList& sources);
    Claude& addDir(const QString& path);
    Claude& sessionId(const QString& uuid);
    Claude& resume(const QString& session);
    Claude& continueSession();
    Claude& forkSession();
    Claude& jsonSchema(const QString& schema);
    Claude& disableSlashCommands();
    Claude& strictMcpConfig();
    Claude& noSessionPersistence();
    Claude& skipPermissions();
    Claude& permissionMode(PermissionMode mode);
    Claude& tools(const QStringList& names);

    QString program() const override;
    QStringList arguments() const override;

private:
    bool m_print = false;
    bool m_verbose = false;
    bool m_disableSlashCommands = false;
    bool m_strictMcpConfig = false;
    bool m_noSessionPersistence = false;
    bool m_skipPermissions = false;
    bool m_continueSession = false;
    bool m_forkSession = false;
    std::optional<QString> m_sessionId;
    std::optional<QString> m_resume;
    std::optional<QString> m_model;
    std::optional<OutputFormat> m_outputFormat;
    std::optional<InputFormat> m_inputFormat;
    std::optional<QString> m_systemPrompt;
    std::optional<QString> m_appendSystemPrompt;
    std::optional<QStringList> m_settingSources;
    QStringList m_addDirs;
    std::optional<QString> m_jsonSchema;
    std::optional<QStringList> m_tools;
    std::optional<PermissionMode> m_permissionMode;
};
