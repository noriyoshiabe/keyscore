#include "TestSupport.h"

#include "core/Controller.h"
#include "core/Document.h"
#include "core/Event.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <initializer_list>
#include <memory>

namespace {

std::shared_ptr<Controller> makeController()
{
    return test::makeController(Document::newDocument(), {800, 200});
}

void send(Controller &controller, KeyEventType type, Key key, bool repeat = false)
{
    controller.window->dispatchKeyEvent(KeyEvent(type, key, KeyModifier::None, repeat));
}

void type(Controller &controller, Key key)
{
    send(controller, KeyEventType::Down, key);
    send(controller, KeyEventType::Up, key);
}

void type(Controller &controller, std::initializer_list<Key> keys)
{
    for (auto key : keys) {
        type(controller, key);
    }
}

const Voice &cursorVoice(Controller &controller)
{
    return *controller.editor->cursorVoice();
}

}

TEST(ControllerTest, RepeatedNoteKeyInsertsOneNote)
{
    auto controller = makeController();

    send(*controller, KeyEventType::Down, Key::C);
    send(*controller, KeyEventType::Down, Key::C, true);
    send(*controller, KeyEventType::Down, Key::C, true);
    send(*controller, KeyEventType::Up, Key::C);

    EXPECT_EQ(cursorVoice(*controller).events.size(), 1u);
}

TEST(ControllerTest, RepeatedKeyUpKeepsTheKeyDown)
{
    auto controller = makeController();

    send(*controller, KeyEventType::Down, Key::C);
    send(*controller, KeyEventType::Up, Key::C, true);
    send(*controller, KeyEventType::Down, Key::C, true);

    EXPECT_TRUE(controller->isKeyDown(Key::C));
    EXPECT_EQ(cursorVoice(*controller).events.size(), 1u);

    send(*controller, KeyEventType::Up, Key::C);

    EXPECT_FALSE(controller->isKeyDown(Key::C));
}

TEST(ControllerTest, ReleaseAllKeysReleasesEveryHeldKey)
{
    auto controller = makeController();

    send(*controller, KeyEventType::Down, Key::C);
    send(*controller, KeyEventType::Down, Key::E);
    controller->releaseAllKeys();

    EXPECT_FALSE(controller->isKeyDown(Key::C));
    EXPECT_FALSE(controller->isKeyDown(Key::E));
}

TEST(ControllerTest, KeyUpWithoutKeyDownIsIgnored)
{
    auto controller = makeController();

    send(*controller, KeyEventType::Up, Key::C);

    EXPECT_FALSE(controller->isKeyDown(Key::C));
    EXPECT_TRUE(cursorVoice(*controller).events.empty());
}

TEST(ControllerTest, NoteNameConfirmsTheTypedNoteValue)
{
    auto controller = makeController();

    type(*controller, {Key::Num1, Key::Num6, Key::C});

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events.begin()->second->duration.time, Fraction(1, 16));
}

TEST(ControllerTest, EnterConfirmsTheNoteValueWithoutANote)
{
    auto controller = makeController();

    type(*controller, {Key::Num4, Key::Period, Key::Enter});

    EXPECT_EQ(controller->editor->selectedNoteValue.time, Fraction(3, 8));
    EXPECT_TRUE(cursorVoice(*controller).events.empty());
    EXPECT_EQ(controller->statusText(), "Note value: dotted quarter    Octave: 4");
}

TEST(ControllerTest, OldNoteValueStaysUntilTheNewOneIsConfirmed)
{
    auto controller = makeController();
    type(*controller, {Key::Num8, Key::Enter});

    type(*controller, {Key::Num1, Key::Num6});

    EXPECT_EQ(controller->editor->selectedNoteValue.time, Fraction(1, 8));
    EXPECT_EQ(controller->statusText(), "Note value: eighth    Typing: 16    Octave: 4");
}

TEST(ControllerTest, InvalidNoteValueKeepsTheKeysAndIgnoresTheNote)
{
    auto controller = makeController();

    type(*controller, {Key::Num3, Key::C});

    EXPECT_TRUE(cursorVoice(*controller).events.empty());
    EXPECT_EQ(controller->statusText(), "Note value: whole    Typing: 3 (3 is not a note value)    Octave: 4");

    type(*controller, {Key::Backspace, Key::Num2, Key::C});

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events.begin()->second->duration.time, Fraction(1, 2));
}

TEST(ControllerTest, EscapeKeepsTheOldNoteValue)
{
    auto controller = makeController();
    type(*controller, {Key::Num8, Key::Enter});

    type(*controller, {Key::Num1, Key::Num6, Key::Escape, Key::C});

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events.begin()->second->duration.time, Fraction(1, 8));
}

TEST(ControllerTest, BackspaceOverTheLastKeyEndsTheTyping)
{
    auto controller = makeController();

    type(*controller, {Key::Num8, Key::Backspace});

    EXPECT_EQ(controller->statusText(), "Note value: whole    Octave: 4");
}
