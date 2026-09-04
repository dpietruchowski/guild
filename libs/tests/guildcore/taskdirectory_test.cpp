#include <QDir>
#include <QFile>
#include <gtest/gtest.h>

#include "guildcore/workspace/workspace.h"
#include "qtprinters.h"

class TaskDirectoryTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        const QString name
            = QString::fromLatin1(::testing::UnitTest::GetInstance()->current_test_info()->name());
        root
            = QDir(QStringLiteral(GUILD_TEST_SCRATCH_DIR)).filePath(QStringLiteral("task-") + name);
        QDir(root).removeRecursively();
    }

    void TearDown() override { QDir(root).removeRecursively(); }

    void makeTask(const QString& status, const QString& name, const QString& content)
    {
        const QString directory
            = root + QStringLiteral("/tasks/") + status + QLatin1Char('/') + name;
        QDir().mkpath(directory);

        QFile file(directory + QStringLiteral("/TASK.md"));
        file.open(QIODevice::WriteOnly);
        file.write(content.toUtf8());
        file.close();
    }

    Workspace workspace() const { return Workspace(root); }

    QString root;
};

TEST_F(TaskDirectoryTest, Fields_ComeFromTheFrontmatter)
{
    makeTask(QStringLiteral("open"), QStringLiteral("fix-parser"),
             QStringLiteral("---\n"
                            "description: the parser drops the last line\n"
                            "assignee: john\n"
                            "priority: high\n"
                            "---\n"
                            "\n"
                            "Fix it. Test first.\n"));

    const TaskDirectory task = workspace().task(QStringLiteral("fix-parser"));

    ASSERT_TRUE(task.isValid());
    EXPECT_EQ(task.description(), QStringLiteral("the parser drops the last line"));
    EXPECT_EQ(task.assignee(), QStringLiteral("john"));
    EXPECT_EQ(task.priority(), TaskPriority::High);
    EXPECT_EQ(task.status(), TaskStatus::Open);
    EXPECT_EQ(task.prompt(), QStringLiteral("Fix it. Test first."));
}

TEST_F(TaskDirectoryTest, MissingPriority_IsMedium)
{
    makeTask(QStringLiteral("open"), QStringLiteral("bare"),
             QStringLiteral("---\nassignee: john\n---\nwork\n"));

    EXPECT_EQ(workspace().task(QStringLiteral("bare")).priority(), TaskPriority::Medium);
}

TEST_F(TaskDirectoryTest, MissingAssignee_IsEmptySoTheTaskIsBacklog)
{
    makeTask(QStringLiteral("open"), QStringLiteral("bare"),
             QStringLiteral("---\npriority: low\n---\nwork\n"));

    EXPECT_TRUE(workspace().task(QStringLiteral("bare")).assignee().isEmpty());
}

TEST_F(TaskDirectoryTest, WithoutFrontmatter_TheWholeFileIsThePrompt)
{
    makeTask(QStringLiteral("open"), QStringLiteral("plain"), QStringLiteral("just do it\n"));

    const TaskDirectory task = workspace().task(QStringLiteral("plain"));

    EXPECT_EQ(task.prompt(), QStringLiteral("just do it"));
    EXPECT_EQ(task.priority(), TaskPriority::Medium);
}

TEST_F(TaskDirectoryTest, ADirectoryWithoutTaskFile_IsNotATask)
{
    QDir().mkpath(root + QStringLiteral("/tasks/open/empty"));

    EXPECT_FALSE(workspace().task(QStringLiteral("empty")).isValid());
    EXPECT_TRUE(workspace().tasks(TaskStatus::Open).isEmpty());
}

TEST_F(TaskDirectoryTest, Tasks_ComeBackHighestPriorityFirst)
{
    makeTask(QStringLiteral("open"), QStringLiteral("a-low"),
             QStringLiteral("---\npriority: low\n---\n"));
    makeTask(QStringLiteral("open"), QStringLiteral("b-highest"),
             QStringLiteral("---\npriority: highest\n---\n"));
    makeTask(QStringLiteral("open"), QStringLiteral("c-medium"), QStringLiteral("---\n---\n"));

    const QList<TaskDirectory> tasks = workspace().tasks(TaskStatus::Open);

    ASSERT_EQ(tasks.size(), 3);
    EXPECT_EQ(tasks.at(0).name(), QStringLiteral("b-highest"));
    EXPECT_EQ(tasks.at(1).name(), QStringLiteral("c-medium"));
    EXPECT_EQ(tasks.at(2).name(), QStringLiteral("a-low"));
}

TEST_F(TaskDirectoryTest, DoneTasks_LiveInTheirOwnDirectory)
{
    makeTask(QStringLiteral("done"), QStringLiteral("shipped"), QStringLiteral("---\n---\n"));

    EXPECT_TRUE(workspace().tasks(TaskStatus::Open).isEmpty());
    ASSERT_EQ(workspace().tasks(TaskStatus::Done).size(), 1);
    EXPECT_EQ(workspace().task(QStringLiteral("shipped")).status(), TaskStatus::Done);
}

TEST_F(TaskDirectoryTest, ATaskNameThatEscapes_IsInvalid)
{
    makeTask(QStringLiteral("open"), QStringLiteral("real"), QStringLiteral("---\n---\n"));

    EXPECT_FALSE(workspace().task(QStringLiteral("../../real")).isValid());
}
