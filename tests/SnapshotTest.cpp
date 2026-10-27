#include "TestSupport.h"

#include "core/Document.h"
#include "core/Event.h"

#include <gtest/gtest.h>

#include <string>

namespace {

void type(Controller &controller, Key key, KeyModifier modifier = KeyModifier::None)
{
    controller.window->dispatchKeyDown(KeyEvent(key, modifier, false));
}

}

TEST(SnapshotTest, KeyboardInput)
{
    auto controller = test::makeController(Document::newDocument(), {800, 200});

    type(*controller, Key::Num4);
    for (auto key : {Key::C, Key::D, Key::E, Key::F}) {
        type(*controller, key);
    }
    type(*controller, Key::Num2);
    type(*controller, Key::G);
    type(*controller, Key::A);
    type(*controller, Key::Num8);
    type(*controller, Key::B);
    type(*controller, Key::C);

    EXPECT_TRUE(test::matchesSnapshot(test::render(*controller), "keyboard-input"));
}

TEST(SnapshotTest, UndoRestoresPreviousState)
{
    auto controller = test::makeController(Document::newDocument(), {800, 200});

    type(*controller, Key::Num4);
    type(*controller, Key::C);
    type(*controller, Key::D);
    type(*controller, Key::Z, KeyModifier::Super);

    EXPECT_TRUE(test::matchesSnapshot(test::render(*controller), "undo"));
}

class MNXSnapshotTest : public testing::TestWithParam<std::string> {};

TEST_P(MNXSnapshotTest, Renders)
{
    auto path = std::string(KEYSCORE_MNX_EXAMPLES_DIR) + "/" + GetParam() + ".json";
    auto document = Document::fromFile(path, test::resourcePath("mnx-schema.json"));
    ASSERT_TRUE(document) << document.error();

    auto controller = test::makeController(std::move(document.value()), {800, 200});
    EXPECT_TRUE(test::matchesSnapshot(test::render(*controller), QString::fromStdString("mnx-" + GetParam())));
}

// The snapshots record the current output, including known bugs
// (e.g. dotted-notes loses its dots). Update them when a fix changes the output.
INSTANTIATE_TEST_SUITE_P(W3C, MNXSnapshotTest,
                         testing::Values("hello-world", "two-bar-c-major-scale", "dotted-notes", "accidentals"),
                         [](const testing::TestParamInfo<std::string> &info) {
                             auto name = info.param;
                             for (auto &c : name) {
                                 if (c == '-') {
                                     c = '_';
                                 }
                             }
                             return name;
                         });
