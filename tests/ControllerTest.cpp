#include "TestSupport.h"

#include "core/Controller.h"
#include "core/Document.h"
#include "core/Event.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <initializer_list>
#include <memory>
#include <vector>

namespace {

std::shared_ptr<Controller> makeController()
{
    return test::makeController(Document::newDocument(), {800, 200});
}

void send(Controller &controller, KeyEventType type, Key key, bool repeat = false, KeyModifier modifier = KeyModifier::None)
{
    controller.window->dispatchKeyEvent(KeyEvent(type, key, modifier, repeat));
}

void type(Controller &controller, Key key)
{
    send(controller, KeyEventType::Down, key);
    send(controller, KeyEventType::Up, key);
}

void type(Controller &controller, Key key, KeyModifier modifier)
{
    send(controller, KeyEventType::Down, key, false, modifier);
    send(controller, KeyEventType::Up, key, false, modifier);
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

TEST(ControllerTest, ModifiersOnNoteNamesWriteAccidentals)
{
    auto controller = makeController();
    type(*controller, {Key::Num8, Key::Enter});

    type(*controller, Key::C, KeyModifier::Shift);
    type(*controller, Key::E, KeyModifier::Alt);
    type(*controller, Key::F, KeyModifier::Control | KeyModifier::Shift);
    type(*controller, Key::B, KeyModifier::Control | KeyModifier::Alt);
    type(*controller, Key::C);

    std::vector<int> alters;
    for (auto &[time, event] : cursorVoice(*controller).events) {
        alters.push_back(event->as<NoteEvent>().notes[0]->pitch.alter);
    }
    // The last C takes the sharp before it in the measure.
    EXPECT_EQ(alters, (std::vector{1, -1, 2, -2, 1}));
}
