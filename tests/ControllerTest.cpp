#include "TestSupport.h"

#include "core/Controller.h"
#include "core/Document.h"
#include "core/Event.h"

#include <gtest/gtest.h>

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
