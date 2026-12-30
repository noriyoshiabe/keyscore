#include "DocumentManager.h"
#include "KeyScript.h"
#include "MainCanvas.h"
#include "QtConverter.h"
#include "core/Document.h"
#include "core/Editor.h"
#include "core/PitchSpelling.h"
#include "core/Type.h"

#include <QCoreApplication>
#include <QEvent>
#include <QFileInfo>
#include <QMetaObject>
#include <QPoint>
#include <QPointF>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QRect>
#include <QScreen>
#include <QSettings>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QVariant>
#include <QWheelEvent>
#include <QtLogging>
#include <gtest/gtest.h>

#include <algorithm>
#include <memory>

namespace {

// A mistake in QML, such as a name that does not resolve, is only a warning at run time.
QStringList qmlWarnings;
QStringList warnings;
QtMessageHandler defaultHandler = nullptr;

void collectQmlWarnings(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    if (type == QtWarningMsg && message.contains(".qml:")) {
        qmlWarnings.append(message);
    }
    if (type == QtWarningMsg) {
        warnings.append(message);
    }
    defaultHandler(type, context, message);
}

class AppTest : public ::testing::Test {
protected:
    QQmlEngine engine;
    std::unique_ptr<DocumentManager> manager;
    QTemporaryDir dir;

    void SetUp() override
    {
        ASSERT_TRUE(dir.isValid());
        qmlWarnings.clear();
        warnings.clear();
        defaultHandler = qInstallMessageHandler(collectQmlWarnings);
        manager = std::make_unique<DocumentManager>(&engine);
    }

    void TearDown() override
    {
        for (auto &window : manager->windows()) {
            delete window;
        }
        manager.reset();
        qInstallMessageHandler(defaultHandler);
        EXPECT_TRUE(qmlWarnings.isEmpty()) << qmlWarnings.join("\n").toStdString();
    }

    QString emptyFile(const QString &name)
    {
        auto path = dir.filePath(name);
        EXPECT_TRUE(Document::newDocument().save(qtconv::path(path)));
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

    // The dialog of the offscreen platform takes the file name from its own text field, so the test gives the file as the dialog would.
    static void chooseSaveFile(QQuickWindow *window, const QString &filePath)
    {
        QMetaObject::invokeMethod(window, "saveAs", QVariant(QUrl::fromLocalFile(filePath)));
    }

    // QTest sends no native key codes, which the note keys need.
    static void typeKeys(QQuickWindow *window, const QString &keys)
    {
        auto sent = keyscript::send(window, keys);
        EXPECT_TRUE(sent) << sent.error().toStdString();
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

    typeKeys(window, "A");

    EXPECT_EQ(window->title(), "Untitled*");
}

// Qt Quick moves the focus with Tab, unless the item takes the key.
TEST_F(AppTest, TabReachesTheCanvas)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);
    auto &editor = *canvas(window)->controller->editor;
    auto &document = *editor.document;

    typeKeys(window, "8 Enter A Tab");

    auto &events = document.parts[0]->staffs[0]->voices[0]->events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events.begin()->second->duration, Fraction(1, 4));
    EXPECT_TRUE(canvas(window)->hasActiveFocus());
}

TEST_F(AppTest, SaveWritesTheFileAndClearsTheMark)
{
    auto path = emptyFile("score.json");
    manager->openFiles({path});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);
    EXPECT_EQ(window->title(), "score.json");

    typeKeys(window, "A");
    EXPECT_EQ(window->title(), "score.json*");

    QTest::keyClick(window, Qt::Key_S, Qt::ControlModifier);

    EXPECT_EQ(window->title(), "score.json");
    EXPECT_FALSE(canvas(window)->controller->editor->slur);
    auto saved = Document::fromFile(qtconv::path(path));
    ASSERT_TRUE(saved) << saved.error();
    EXPECT_EQ(saved->document.parts[0]->staffs[0]->voices[0]->events.size(), 1u);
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
    typeKeys(window, "A");

    QTest::keyClick(window, Qt::Key_S, Qt::ControlModifier | Qt::ShiftModifier);
    ASSERT_TRUE(dialogVisible(window, "saveDialog"));
    chooseSaveFile(window, dir.filePath("missing/score.json"));

    EXPECT_TRUE(dialogVisible(window, "messageDialog"));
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
    typeKeys(untitled, "A");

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

TEST_F(AppTest, CloseOfAModifiedWindowAsks)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);
    typeKeys(window, "A");

    QTest::keyClick(window, Qt::Key_W, Qt::ControlModifier);

    EXPECT_TRUE(dialogVisible(window, "closeDialog"));
    ASSERT_TRUE(onlyWindow());
}

TEST_F(AppTest, CloseWithoutSavingClosesTheWindow)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);
    typeKeys(window, "A");

    QMetaObject::invokeMethod(window, "closeWithoutSaving");
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    EXPECT_TRUE(manager->windows().empty());
}

TEST_F(AppTest, SaveAndCloseSavesToTheFile)
{
    auto path = emptyFile("score.json");
    manager->openFiles({path});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);
    typeKeys(window, "A");

    QMetaObject::invokeMethod(window, "saveAndClose");
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    EXPECT_TRUE(manager->windows().empty());
    auto saved = Document::fromFile(qtconv::path(path));
    ASSERT_TRUE(saved) << saved.error();
    EXPECT_EQ(saved->document.parts[0]->staffs[0]->voices[0]->events.size(), 1u);
}

TEST_F(AppTest, SaveAndCloseOfAnUntitledDocumentClosesAfterTheSaveDialog)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);
    typeKeys(window, "A");

    QMetaObject::invokeMethod(window, "saveAndClose");
    ASSERT_TRUE(dialogVisible(window, "saveDialog"));
    chooseSaveFile(window, dir.filePath("score.json"));
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    EXPECT_TRUE(manager->windows().empty());
    EXPECT_TRUE(QFileInfo::exists(dir.filePath("score.json")));
}

TEST_F(AppTest, CanceledSaveDialogKeepsTheWindowOpen)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);
    typeKeys(window, "A");
    auto *saveDialog = window->findChild<QObject *>("saveDialog");
    ASSERT_TRUE(saveDialog);

    QMetaObject::invokeMethod(window, "saveAndClose");
    QMetaObject::invokeMethod(saveDialog, "reject");

    ASSERT_TRUE(onlyWindow());

    // A later save from the dialog does not close the window.
    chooseSaveFile(window, dir.filePath("score.json"));

    ASSERT_TRUE(onlyWindow());
    EXPECT_EQ(window->title(), "score.json");
}

TEST_F(AppTest, QuitAsksTheWindowsWithChangesInTurn)
{
    manager->openFiles({});
    manager->newDocument();
    // Only the active window takes keys, so the notes go in through the editors.
    for (auto &window : manager->windows()) {
        canvas(window)->controller->editor->note(semitones({0, 4, NoteStep::C}));
    }

    QEvent quit(QEvent::Quit);
    QCoreApplication::sendEvent(QCoreApplication::instance(), &quit);

    ASSERT_EQ(manager->windows().size(), 2u);
    auto asking = std::ranges::count_if(manager->windows(), [](auto &window) { return dialogVisible(window, "closeDialog"); });
    ASSERT_EQ(asking, 1);
    auto *first = dialogVisible(manager->windows()[0], "closeDialog") ? manager->windows()[0].data() : manager->windows()[1].data();

    QMetaObject::invokeMethod(first, "closeWithoutSaving");
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::sendPostedEvents();

    auto *second = onlyWindow();
    ASSERT_TRUE(second);
    EXPECT_TRUE(dialogVisible(second, "closeDialog"));
}

TEST_F(AppTest, CancelStopsTheQuit)
{
    manager->openFiles({});
    manager->newDocument();
    // Only the active window takes keys, so the notes go in through the editors.
    for (auto &window : manager->windows()) {
        canvas(window)->controller->editor->note(semitones({0, 4, NoteStep::C}));
    }

    QEvent quit(QEvent::Quit);
    QCoreApplication::sendEvent(QCoreApplication::instance(), &quit);
    auto *first = dialogVisible(manager->windows()[0], "closeDialog") ? manager->windows()[0].data() : manager->windows()[1].data();
    QMetaObject::invokeMethod(first, "cancelClose");

    // A close after the canceled quit does not go on with it.
    QMetaObject::invokeMethod(first, "closeWithoutSaving");
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::sendPostedEvents();

    auto *second = onlyWindow();
    ASSERT_TRUE(second);
    EXPECT_FALSE(dialogVisible(second, "closeDialog"));
}

TEST_F(AppTest, FilesThatDoNotOpenAtStartAreShown)
{
    manager->openFiles({dir.filePath("missing.json")});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);

    EXPECT_EQ(window->title(), "Untitled");
    ASSERT_TRUE(dialogVisible(window, "messageDialog"));
    auto detail = window->findChild<QObject *>("messageDialog")->property("informativeText").toString();
    EXPECT_TRUE(detail.contains("missing.json")) << detail.toStdString();
}

TEST_F(AppTest, WarningsOfAFileAreShownWithTheirPlaces)
{
    manager->openFiles({QStringLiteral(KEYSCORE_TEST_DATA_DIR "/skipped-notation.json")});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);

    EXPECT_EQ(window->title(), "skipped-notation.json");
    ASSERT_TRUE(dialogVisible(window, "messageWindow"));
    auto *dialog = window->findChild<QObject *>("messageWindow");
    EXPECT_EQ(dialog->property("text").toString(), "Some notation in skipped-notation.json was skipped.");
    auto summary = dialog->property("informativeText").toString();
    EXPECT_TRUE(summary.contains("Grace notes are skipped, in part 1, measure 2.")) << summary.toStdString();
    auto details = dialog->property("detailedText").toString();
    EXPECT_EQ(details.split("\n").size(), 4) << details.toStdString();
}

TEST_F(AppTest, WarningsOfFilesAreListedUnderTheirNames)
{
    manager->openFiles({QStringLiteral(KEYSCORE_TEST_DATA_DIR "/skipped-notation.json"), QStringLiteral(KEYSCORE_TEST_DATA_DIR "/unknown-properties-and-content.json")});
    auto *window = manager->windows().back().data();

    ASSERT_TRUE(dialogVisible(window, "messageWindow"));
    auto *dialog = window->findChild<QObject *>("messageWindow");
    EXPECT_EQ(dialog->property("informativeText").toString(),
              "skipped-notation.json: 4 kinds of notation, the first in measure 1.\n"
              "unknown-properties-and-content.json: 1 kind of notation, in part 1, measure 1.");
    auto details = dialog->property("detailedText").toString().split("\n");
    ASSERT_EQ(details.size(), 7) << details.join("\n").toStdString();
    EXPECT_EQ(details[0], "skipped-notation.json");
    EXPECT_TRUE(details[1].startsWith("    measure 1: ")) << details[1].toStdString();
    EXPECT_EQ(details[5], "unknown-properties-and-content.json");
}

TEST_F(AppTest, AManagerThatLogsMessagesShowsNone)
{
    manager->setLogsMessages(true);
    manager->openFiles({QStringLiteral(KEYSCORE_TEST_DATA_DIR "/skipped-notation.json")});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);

    EXPECT_FALSE(dialogVisible(window, "messageWindow"));
    EXPECT_FALSE(dialogVisible(window, "messageDialog"));
    auto logged = warnings.filter("Some notation in skipped-notation.json was skipped.\n");
    ASSERT_EQ(logged.size(), 1) << warnings.join("\n").toStdString();
    EXPECT_TRUE(logged[0].contains("part 1, measure 2: Grace notes are skipped")) << logged[0].toStdString();
}

TEST_F(AppTest, FileWithNonASCIINameOpensAndSaves)
{
    auto path = emptyFile(u8"楽譜.json");
    manager->openFiles({path});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);
    EXPECT_EQ(window->title(), QString::fromUtf8(u8"楽譜.json"));

    typeKeys(window, "A");
    QTest::keyClick(window, Qt::Key_S, Qt::ControlModifier);

    EXPECT_EQ(window->title(), QString::fromUtf8(u8"楽譜.json"));
}

TEST_F(AppTest, KeyScriptTypesTheKeys)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);

    auto sent = keyscript::send(window, "8 Enter A > D Ctrl+Shift+S");

    ASSERT_TRUE(sent) << sent.error().toStdString();
    auto &events = canvas(window)->controller->editor->cursorVoice()->events;
    ASSERT_EQ(events.size(), 2u);
    EXPECT_EQ(events.rbegin()->second->as<NoteEvent>().notes[0]->pitch, (Pitch{0, 5, NoteStep::E}));
    EXPECT_TRUE(dialogVisible(window, "saveDialog"));
}

// Without a native key code, as on macOS the code 0 is the key `A`, these must not enter notes.
TEST_F(AppTest, KeyScriptGivesOtherKeysNoPlace)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);

    typeKeys(window, "8 Enter Right C Z Escape");

    EXPECT_TRUE(canvas(window)->controller->editor->cursorVoice()->events.empty());
}

TEST_F(AppTest, KeyScriptRefusesAKeyItCannotRead)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);

    auto sent = keyscript::send(window, "A Foo S");

    ASSERT_FALSE(sent);
    EXPECT_EQ(sent.error(), "Foo");
    EXPECT_TRUE(canvas(window)->controller->editor->cursorVoice()->events.empty());
}

// An A4 page is higher than the window, so even an empty document scrolls.
TEST_F(AppTest, WheelScrollsTheCanvasAndTheScrollBar)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);
    auto *mainCanvas = canvas(window);
    auto *scrollBar = window->findChild<QObject *>("scrollBar");
    ASSERT_TRUE(scrollBar);
    ASSERT_LT(mainCanvas->viewportHeight(), mainCanvas->contentHeight());

    QPointF position(100, 100);
    QWheelEvent wheel(position, window->mapToGlobal(position), QPoint(), QPoint(0, -120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
    QCoreApplication::sendEvent(window, &wheel);

    EXPECT_GT(mainCanvas->scrollTop(), 0);
    EXPECT_NEAR(scrollBar->property("position").toReal(), mainCanvas->scrollTop() / mainCanvas->contentHeight(), 1e-6);
}

TEST_F(AppTest, ScrollBarScrollsTheCanvas)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);
    auto *mainCanvas = canvas(window);
    auto *scrollBar = window->findChild<QObject *>("scrollBar");
    ASSERT_TRUE(scrollBar);

    scrollBar->setProperty("position", 0.1);

    EXPECT_NEAR(mainCanvas->scrollTop(), 0.1 * mainCanvas->contentHeight(), 1e-3);
}

namespace {

class WindowPlacementTest : public AppTest {
protected:
    std::unique_ptr<QSettings> settings;

    void SetUp() override
    {
        AppTest::SetUp();
        settings = std::make_unique<QSettings>(dir.filePath("settings.ini"), QSettings::IniFormat);
        manager = std::make_unique<DocumentManager>(&engine, settings.get());
    }

    // Quits the app with its windows, and starts it again with the same settings.
    void restart()
    {
        for (auto &window : manager->windows()) {
            delete window;
        }
        manager = std::make_unique<DocumentManager>(&engine, settings.get());
    }
};

}

TEST_F(WindowPlacementTest, WindowOpensWhereTheLastWindowWas)
{
    manager->openFiles({});
    auto *window = onlyWindow();
    ASSERT_TRUE(window);
    QRect placement(40, 50, 500, 400);
    window->setGeometry(placement);
    // The platform tells the window its new geometry through an event.
    QCoreApplication::processEvents();

    restart();
    manager->openFiles({});

    window = onlyWindow();
    ASSERT_TRUE(window);
    EXPECT_EQ(window->geometry(), placement);
}

TEST_F(WindowPlacementTest, NextWindowOpensBelowAndRightOfTheLast)
{
    manager->openFiles({});
    auto *first = onlyWindow();
    ASSERT_TRUE(first);
    first->setGeometry(40, 50, 500, 400);
    QCoreApplication::processEvents();

    manager->newDocument();

    ASSERT_EQ(manager->windows().size(), 2u);
    auto second = manager->windows().back()->geometry();
    EXPECT_EQ(second.size(), QSize(500, 400));
    EXPECT_GT(second.left(), 40);
    EXPECT_GT(second.top(), 50);
}

TEST_F(WindowPlacementTest, WindowOffTheScreenComesBack)
{
    settings->setValue("window/geometry", QRect(5000, 5000, 500, 400));

    manager->openFiles({});

    auto *window = onlyWindow();
    ASSERT_TRUE(window);
    EXPECT_TRUE(window->screen()->availableGeometry().contains(window->geometry()));
    EXPECT_EQ(window->size(), QSize(500, 400));
}
