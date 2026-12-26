#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTest>
#include <gtest/gtest.h>

#include "guildfixture.h"
#include "guildviewmodels/appearance.h"
#include "guildviewmodels/guildviewmodel.h"
#include "qtprinters.h"

static QStringList warnings;

static void collectWarnings(QtMsgType type, const QMessageLogContext&, const QString& message)
{
    const bool closedDuringStatusCheck
        = message.startsWith(QStringLiteral("QProcess: Destroyed while process"));
    if (type != QtDebugMsg && type != QtInfoMsg && !closedDuringStatusCheck)
    {
        warnings.append(message);
    }
}

class WindowTest : public GuildTest
{
protected:
    void SetUp() override
    {
        GuildTest::SetUp();
        QDir().mkpath(root + QStringLiteral("/agents/kate"));
        warnings.clear();
        previousHandler = qInstallMessageHandler(collectWarnings);
    }

    void TearDown() override
    {
        engine.reset();
        appearance.reset();
        guild.reset();
        qInstallMessageHandler(previousHandler);
        EXPECT_EQ(warnings, QStringList());
        GuildTest::TearDown();
    }

    void open()
    {
        engine.reset();
        guild = std::make_unique<GuildViewModel>(Workspace(root));
        appearance = std::make_unique<Appearance>(root + QStringLiteral("/settings.ini"));
        engine = std::make_unique<QQmlApplicationEngine>();
        engine->setInitialProperties(
            { { QStringLiteral("guild"), QVariant::fromValue(guild.get()) },
              { QStringLiteral("appearance"), QVariant::fromValue(appearance.get()) } });
        engine->load(QUrl::fromLocalFile(QStringLiteral(GUILD_QML_DIR "/Main.qml")));
        ASSERT_EQ(engine->rootObjects().size(), 1);
        window = qobject_cast<QQuickWindow*>(engine->rootObjects().first());
        ASSERT_TRUE(QTest::qWaitForWindowExposed(window));
    }

    bool reachesState(const QString& state) const
    {
        return QTest::qWaitFor([&]() { return guild->current()->state() == state; });
    }

    QQuickItem* item(const QString& name) const { return find(window->contentItem(), name); }

    static QQuickItem* find(QQuickItem* parent, const QString& name)
    {
        for (QQuickItem* child : parent->childItems())
        {
            if (child->objectName() == name && child->isVisible())
            {
                return child;
            }
            if (QQuickItem* found = find(child, name))
            {
                return found;
            }
        }
        return nullptr;
    }

    QString textOf(const QString& name) const
    {
        const QQuickItem* found = item(name);
        return found ? found->property("text").toString() : QString();
    }

    void click(const QString& name)
    {
        ASSERT_TRUE(QTest::qWaitFor([&]() { return item(name) != nullptr; }));
        window->grabWindow();
        QQuickItem* target = item(name);
        QTest::mouseClick(
            window, Qt::LeftButton, Qt::NoModifier,
            target->mapToScene(QPointF(target->width() / 2, target->height() / 2)).toPoint());
    }

    void type(const QString& text)
    {
        for (const QChar character : text)
        {
            QTest::keyClick(window, character.toLatin1());
        }
    }

    std::unique_ptr<GuildViewModel> guild;
    std::unique_ptr<Appearance> appearance;
    std::unique_ptr<QQmlApplicationEngine> engine;
    QQuickWindow* window = nullptr;
    QtMessageHandler previousHandler = nullptr;
};

TEST_F(WindowTest, Enter_SendsAndShiftEnterBreaksTheLine)
{
    open();

    type(QStringLiteral("one"));
    QTest::keyClick(window, Qt::Key_Return, Qt::ShiftModifier);
    type(QStringLiteral("two"));
    EXPECT_TRUE(queue().isEmpty());
    QTest::keyClick(window, Qt::Key_Return);

    ASSERT_EQ(queue().size(), 1);
    EXPECT_EQ(readFile(QStringLiteral("agents/john/mailbox/inbox/") + queue().first()),
              QStringLiteral("one\ntwo"));
    EXPECT_TRUE(textOf(QStringLiteral("messageInput")).isEmpty());
    EXPECT_TRUE(QTest::qWaitFor(
        [this]()
        {
            return textOf(QStringLiteral("waitingText"))
                == QStringLiteral("Waiting until the agent is started");
        }));
}

TEST_F(WindowTest, Draft_StaysWithItsAgent)
{
    open();

    type(QStringLiteral("for john"));
    click(QStringLiteral("agentRow-kate"));
    EXPECT_EQ(textOf(QStringLiteral("headerName")), QStringLiteral("kate"));
    EXPECT_TRUE(textOf(QStringLiteral("messageInput")).isEmpty());

    click(QStringLiteral("agentRow-john"));
    EXPECT_EQ(textOf(QStringLiteral("messageInput")), QStringLiteral("for john"));
}

TEST_F(WindowTest, PowerButton_StartsAndStopsTheAgent)
{
    open();
    ASSERT_TRUE(reachesState(QStringLiteral("stopped")));

    click(QStringLiteral("powerButton"));
    ASSERT_TRUE(
        QTest::qWaitFor([this]() { return recordedCalls().contains(QStringLiteral("run")); }));
    setContainerState("running");
    ASSERT_TRUE(reachesState(QStringLiteral("idle")));

    click(QStringLiteral("powerButton"));
    ASSERT_TRUE(
        QTest::qWaitFor([this]() { return recordedCalls().contains(QStringLiteral("stop")); }));
    setContainerState("exited");
    ASSERT_TRUE(reachesState(QStringLiteral("stopped")));
}

TEST_F(WindowTest, TurnStartedByAnotherAgent_LooksLikeAnyOther)
{
    appendLog(R"({"type":"guild","event":"started","message":"1","from":"kate",)"
              R"("text":"[from: kate]\n\nsecret"})");
    appendLog(R"({"type":"assistant","message":{"content":[{"type":"tool_use","name":"Bash",)"
              R"("input":{"command":"guild send kate secret"}},{"type":"text","text":"done"}]}})");
    open();

    ASSERT_TRUE(
        QTest::qWaitFor([this]() { return item(QStringLiteral("stepsSummary")) != nullptr; }));
    EXPECT_EQ(textOf(QStringLiteral("stepsSummary")), QStringLiteral("Message to kate"));
    EXPECT_TRUE(textOf(QStringLiteral("messageText")).contains(QStringLiteral("done")));
    EXPECT_EQ(item(QStringLiteral("bubble")), nullptr);
}

TEST_F(WindowTest, Colour_FollowsTheAgent)
{
    open();
    const auto desk = [this]() { return window->property("color").value<QColor>(); };
    QTest::qWait(400);
    const QColor atJohn = desk();

    click(QStringLiteral("agentRow-kate"));
    EXPECT_TRUE(QTest::qWaitFor([&]() { return desk() != atJohn; }));

    click(QStringLiteral("agentRow-john"));
    EXPECT_TRUE(QTest::qWaitFor([&]() { return desk() == atJohn; }));
}

TEST_F(WindowTest, NightMode_IsRememberedAndCanBeTurnedOff)
{
    const auto lightness
        = [this]() { return window->property("color").value<QColor>().lightness(); };
    open();
    EXPECT_GT(lightness(), 128);

    click(QStringLiteral("nightSwitch"));
    EXPECT_LT(lightness(), 64);

    open();
    EXPECT_LT(lightness(), 64);

    click(QStringLiteral("nightSwitch"));
    EXPECT_GT(lightness(), 128);
}

TEST_F(WindowTest, LongConversation_FollowsTheEndUntilScrolledAway)
{
    const QByteArray reply
        = R"({"type":"assistant","message":{"content":[{"type":"text","text":"a\n\nb\n\nc"}]}})";
    for (int i = 0; i < 40; ++i)
    {
        appendLog(reply);
    }
    open();

    QQuickItem* list = item(QStringLiteral("conversation"));
    ASSERT_NE(list, nullptr);
    const auto atEnd = [list]() { return list->property("atYEnd").toBool(); };
    ASSERT_TRUE(QTest::qWaitFor(atEnd));

    appendLog(reply);
    ASSERT_TRUE(QTest::qWaitFor([list]() { return list->property("count").toInt() == 41; }));
    EXPECT_TRUE(QTest::qWaitFor(atEnd));

    const QPoint middle = list->mapToScene(QPointF(list->width() / 2, 100)).toPoint();
    for (int i = 0; i < 5; ++i)
    {
        QWheelEvent wheel(middle, window->mapToGlobal(middle), QPoint(), QPoint(0, 240),
                          Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(window, &wheel);
    }
    ASSERT_TRUE(QTest::qWaitFor([this]() { return item(QStringLiteral("jumpToEnd")) != nullptr; }));
    appendLog(reply);
    ASSERT_TRUE(QTest::qWaitFor([list]() { return list->property("count").toInt() == 42; }));
    QTest::qWait(100);
    EXPECT_FALSE(atEnd());

    click(QStringLiteral("jumpToEnd"));
    EXPECT_TRUE(QTest::qWaitFor(atEnd));
}

TEST_F(WindowTest, WorkspaceWithoutAgents_SaysWhereItLooked)
{
    QDir(root + QStringLiteral("/agents")).removeRecursively();
    open();

    EXPECT_TRUE(textOf(QStringLiteral("noAgents")).contains(root));
}
