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

    void makeTask(const QString& name, const QString& content)
    {
        const QString directory = root + QStringLiteral("/tasks/") + name;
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
    makeTask(QStringLiteral("fix-parser"),
             QStringLiteral("---\n"
                            "description: the parser drops a line\n"
                            "assignee: john\n"
                            "status: in-progress\n"
                            "priority: high\n"
                            "---\n"
                            "\n"
                            "Fix it. Test first.\n"));

    const TaskDirectory task = workspace().task(QStringLiteral("fix-parser"));

    ASSERT_TRUE(task.isValid());
    EXPECT_EQ(task.description(), QStringLiteral("the parser drops a line"));
    EXPECT_EQ(task.assignee(), QStringLiteral("john"));
    EXPECT_EQ(task.status(), TaskStatus::InProgress);
    EXPECT_EQ(task.priority(), TaskPriority::High);
    EXPECT_EQ(task.prompt(), QStringLiteral("Fix it. Test first."));
}

TEST_F(TaskDirectoryTest, MissingStatus_IsOpen)
{
    makeTask(QStringLiteral("bare"), QStringLiteral("---\nassignee: john\n---\nwork\n"));

    EXPECT_EQ(workspace().task(QStringLiteral("bare")).status(), TaskStatus::Open);
}

TEST_F(TaskDirectoryTest, ClosedStatus_IsRead)
{
    makeTask(QStringLiteral("shipped"), QStringLiteral("---\nstatus: closed\n---\n"));

    EXPECT_EQ(workspace().task(QStringLiteral("shipped")).status(), TaskStatus::Closed);
}

TEST_F(TaskDirectoryTest, MissingPriority_IsMedium)
{
    makeTask(QStringLiteral("bare"), QStringLiteral("---\nassignee: john\n---\nwork\n"));

    EXPECT_EQ(workspace().task(QStringLiteral("bare")).priority(), TaskPriority::Medium);
}

TEST_F(TaskDirectoryTest, MissingAssignee_IsEmptySoTheTaskIsBacklog)
{
    makeTask(QStringLiteral("bare"), QStringLiteral("---\npriority: low\n---\nwork\n"));

    EXPECT_TRUE(workspace().task(QStringLiteral("bare")).assignee().isEmpty());
}

TEST_F(TaskDirectoryTest, WithoutFrontmatter_TheWholeFileIsThePrompt)
{
    makeTask(QStringLiteral("plain"), QStringLiteral("just do it\n"));

    const TaskDirectory task = workspace().task(QStringLiteral("plain"));

    EXPECT_EQ(task.prompt(), QStringLiteral("just do it"));
    EXPECT_EQ(task.status(), TaskStatus::Open);
    EXPECT_EQ(task.priority(), TaskPriority::Medium);
}

TEST_F(TaskDirectoryTest, ADirectoryWithoutTaskFile_IsNotATask)
{
    QDir().mkpath(root + QStringLiteral("/tasks/empty"));

    EXPECT_FALSE(workspace().task(QStringLiteral("empty")).isValid());
    EXPECT_TRUE(workspace().tasks().isEmpty());
}

TEST_F(TaskDirectoryTest, Tasks_ComeBackHighestPriorityFirst)
{
    makeTask(QStringLiteral("a-low"), QStringLiteral("---\npriority: low\n---\n"));
    makeTask(QStringLiteral("b-highest"), QStringLiteral("---\npriority: highest\n---\n"));
    makeTask(QStringLiteral("c-medium"), QStringLiteral("---\n---\n"));

    const QList<TaskDirectory> tasks = workspace().tasks();

    ASSERT_EQ(tasks.size(), 3);
    EXPECT_EQ(tasks.at(0).name(), QStringLiteral("b-highest"));
    EXPECT_EQ(tasks.at(1).name(), QStringLiteral("c-medium"));
    EXPECT_EQ(tasks.at(2).name(), QStringLiteral("a-low"));
}

TEST_F(TaskDirectoryTest, Tasks_KeepClosedOnesInTheSamePlace)
{
    makeTask(QStringLiteral("shipped"), QStringLiteral("---\nstatus: closed\n---\n"));
    makeTask(QStringLiteral("todo"), QStringLiteral("---\n---\n"));

    EXPECT_EQ(workspace().tasks().size(), 2);
}

TEST_F(TaskDirectoryTest, ATaskNameThatEscapes_IsInvalid)
{
    makeTask(QStringLiteral("real"), QStringLiteral("---\n---\n"));

    EXPECT_FALSE(workspace().task(QStringLiteral("../../real")).isValid());
}
