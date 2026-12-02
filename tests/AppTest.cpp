#include "DocumentManager.h"
#include "MainCanvas.h"
#include "core/Document.h"

#include <QCoreApplication>
#include <QEvent>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <gtest/gtest.h>

#include <memory>
#include <string>

namespace {

class AppTest : public ::testing::Test {
protected:
    QQmlEngine engine;
    std::unique_ptr<DocumentManager> manager;
    QTemporaryDir dir;

    void SetUp() override
    {
        ASSERT_TRUE(dir.isValid());
        manager = std::make_unique<DocumentManager>(&engine);
    }

    void TearDown() override
    {
        for (auto &window : manager->windows()) {
            delete window;
        }
        manager.reset();
    }

    QString emptyFile(const QString &name)
    {
        auto path = dir.filePath(name);
        EXPECT_TRUE(Document::newDocument().save(path.toStdString()));
        return path;
    }

    QQuickWindow *onlyWindow()
    {
        // Closed windows are deleted later.
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        EXPECT_EQ(manager->windows().size(), 1u);
        auto *window = manager->windows().empty() ? nullptr : manager->windows().front().data();
        if (window) {
            EXPECT_TRUE(QTest::qWaitForWindowExposed(window));
        }
        return window;
    }

    static MainCanvas *canvas(QQuickWindow *window)
    {
        return window->findChild<MainCanvas *>("mainCanvas");
    }

    static bool dialogVisible(QQuickWindow *window, const char *name)
    {
        auto *dialog = window->findChild<QObject *>(name);
        return dialog && dialog->property("visible").toBool();
    }
};

}

TEST_F(AppTest, NewDocumentIsUntitledAndMarkedWhenChanged)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);

    EXPECT_EQ(window->title(), "Untitled");

    QTest::keyClick(window, Qt::Key_C);

    EXPECT_EQ(window->title(), "Untitled*");
}

TEST_F(AppTest, SaveWritesTheFileAndClearsTheMark)
{
    auto path = emptyFile("score.json");
    manager->openFiles({path});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);
    EXPECT_EQ(window->title(), "score.json");

    QTest::keyClick(window, Qt::Key_C);
    EXPECT_EQ(window->title(), "score.json*");

    QTest::keyClick(window, Qt::Key_S, Qt::ControlModifier);

    EXPECT_EQ(window->title(), "score.json");
    EXPECT_FALSE(canvas(window)->controller->editor->slur);
    auto saved = Document::fromFile(path.toStdString(), QCoreApplication::applicationDirPath().toStdString() + "/resources/mnx-schema.json");
    ASSERT_TRUE(saved) << saved.error();
    EXPECT_EQ(saved->parts[0]->staffs[0]->voices[0]->events.size(), 1u);
}

TEST_F(AppTest, SaveOfAnUntitledDocumentAsksForAFile)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);

    QTest::keyClick(window, Qt::Key_S, Qt::ControlModifier);

    EXPECT_TRUE(dialogVisible(window, "saveDialog"));
}

TEST_F(AppTest, FailedSaveShowsTheError)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);
    QTest::keyClick(window, Qt::Key_C);

    auto *saveDialog = window->findChild<QObject *>("saveDialog");
    ASSERT_TRUE(saveDialog);
    QTest::keyClick(window, Qt::Key_S, Qt::ControlModifier | Qt::ShiftModifier);
    saveDialog->setProperty("selectedFile", QUrl::fromLocalFile(dir.filePath("missing/score.json")));
    QMetaObject::invokeMethod(saveDialog, "accept");

    EXPECT_TRUE(dialogVisible(window, "errorDialog"));
    EXPECT_EQ(window->title(), "Untitled*");
}

TEST_F(AppTest, NewDocumentKeyOpensAnotherWindow)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);

    QTest::keyClick(window, Qt::Key_N, Qt::ControlModifier);

    EXPECT_EQ(manager->windows().size(), 2u);
}

TEST_F(AppTest, CloseKeyClosesTheWindow)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);

    QTest::keyClick(window, Qt::Key_W, Qt::ControlModifier);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    EXPECT_TRUE(manager->windows().empty());
}

TEST_F(AppTest, OpeningAnOpenFileBringsItsWindowForward)
{
    auto path = emptyFile("score.json");
    manager->openFiles({path});

    EXPECT_EQ(manager->open(QUrl::fromLocalFile(dir.path() + "/./score.json"), nullptr), "");

    EXPECT_EQ(manager->windows().size(), 1u);
}

TEST_F(AppTest, OpenReplacesAnUntitledWindowWithoutChanges)
{
    auto path = emptyFile("score.json");
    manager->openFiles({});
    auto *untitled = onlyWindow();
    ASSERT_TRUE(untitled);

    EXPECT_EQ(manager->open(QUrl::fromLocalFile(path), untitled), "");

    auto *window = onlyWindow();
    ASSERT_TRUE(window);
    EXPECT_EQ(window->title(), "score.json");
}

TEST_F(AppTest, OpenKeepsAnUntitledWindowWithChanges)
{
    auto path = emptyFile("score.json");
    manager->openFiles({});
    auto *untitled = onlyWindow();
    ASSERT_TRUE(untitled);
    QTest::keyClick(untitled, Qt::Key_C);

    manager->open(QUrl::fromLocalFile(path), untitled);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    EXPECT_EQ(manager->windows().size(), 2u);
}

TEST_F(AppTest, FileThatDoesNotOpenGivesTheReason)
{
    manager->openFiles({});

    auto error = manager->open(QUrl::fromLocalFile(dir.filePath("missing.json")), nullptr);

    EXPECT_FALSE(error.isEmpty());
    EXPECT_EQ(manager->windows().size(), 1u);
}
