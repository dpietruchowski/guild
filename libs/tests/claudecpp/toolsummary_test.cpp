#include "qtprinters.h"

#include <claudecpp/process/toolsummary.h>

#include <gtest/gtest.h>

static QString summary(const QString& name, const QJsonObject& input, int limit = 100)
{
    return toolSummary({ { "name", name }, { "input", input } }, limit);
}

TEST(ToolSummaryTest, Bash_ShowsTheCommandNotTheDescription)
{
    EXPECT_EQ(summary("Bash", { { "command", "ls /guild" }, { "description", "List" } }),
              QStringLiteral("Bash ls /guild"));
}

TEST(ToolSummaryTest, Skill_ShowsItsArguments)
{
    EXPECT_EQ(summary("Skill", { { "skill", "find-task" }, { "args", "status: open" } }),
              QStringLiteral("Skill find-task: status: open"));
    EXPECT_EQ(summary("Skill", { { "skill", "find-task" } }), QStringLiteral("Skill find-task"));
}

TEST(ToolSummaryTest, FileTool_ShowsThePathNotTheContent)
{
    EXPECT_EQ(summary("Write", { { "content", "text" }, { "file_path", "/work/a.md" } }),
              QStringLiteral("Write /work/a.md"));
}

TEST(ToolSummaryTest, UnknownTool_ShowsItsFirstText)
{
    EXPECT_EQ(summary("New", { { "count", 3 }, { "subject", "hello" } }),
              QStringLiteral("New hello"));
}

TEST(ToolSummaryTest, NoText_ShowsOnlyTheName)
{
    EXPECT_EQ(summary("New", { { "count", 3 } }), QStringLiteral("New"));
}

TEST(ToolSummaryTest, ManyLines_BecomeOne)
{
    EXPECT_EQ(summary("Bash", { { "command", "one\n  two\n" } }), QStringLiteral("Bash one two"));
}

TEST(ToolSummaryTest, LongText_IsCutToTheLimit)
{
    EXPECT_EQ(summary("Bash", { { "command", "123456" } }, 11), QStringLiteral("Bash 123456"));
    EXPECT_EQ(summary("Bash", { { "command", "1234567" } }, 11), QStringLiteral("Bash 12345…"));
}
