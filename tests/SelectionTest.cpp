#include "TestSupport.h"

#include "core/Controller.h"
#include "core/Document.h"
#include "core/Event.h"
#include "core/Layout.h"
#include "core/Type.h"
#include "core/View.h"
#include "core/Window.h"

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <unordered_set>
#include <utility>

namespace {

void type(Controller &controller, Key key)
{
    controller.window->dispatchKeyEvent(KeyEvent(KeyEventType::Down, key, KeyModifier::None, false));
    controller.window->dispatchKeyEvent(KeyEvent(KeyEventType::Up, key, KeyModifier::None, false));
}

// The center of the first view showing a T, in the coordinates of the parent of `view`.
template <typename T>
std::optional<Point> centerOf(const View &view)
{
    if (view.layout && view.layout->is<T>()) {
        return view.frame.origin + Point(view.frame.size.width / 2, view.frame.size.height / 2);
    }
    for (auto &child : view.children) {
        if (auto center = centerOf<T>(*child)) {
            return *center + view.frame.origin + view.offset;
        }
    }
    return std::nullopt;
}

// Window::transformMouseEvent in reverse: from staff spaces with y up to pixels with y down.
// The tests show no paper, so the top of the first page is at the top of the window until it scrolls.
Point toPixel(const Window &window, Point point)
{
    return {point.x * window.pixelPerEM, (window.pageFormat.size.height - window.scrollTop() - point.y) * window.pixelPerEM};
}

void click(Controller &controller, Point pixel)
{
    controller.window->dispatchMouseDown(MouseEvent(MouseEventType::Down, MouseButton::Left, pixel));
    controller.window->dispatchMouseUp(MouseEvent(MouseEventType::Up, MouseButton::Left, pixel));
}

template <typename T>
void clickOn(Controller &controller)
{
    auto center = centerOf<T>(*controller.window->rootView);
    ASSERT_TRUE(center);
    auto hit = controller.window->rootView->hitTest(*center);
    ASSERT_TRUE(hit && hit->layout && hit->layout->template is<T>());
    click(controller, toPixel(*controller.window, *center));
}

std::shared_ptr<Controller> makeControllerWithOneNote()
{
    auto controller = test::makeController(Document::newDocument(), {800, 200});
    type(*controller, Key::Num4);
    type(*controller, Key::C);
    controller->window->layout();
    return controller;
}

}

TEST(SelectionTest, ClickOnNoteSelectsIt)
{
    auto controller = makeControllerWithOneNote();
    auto &noteEvent = controller->editor->document->parts[0]->staffs[0]->voices[0]->events.begin()->second->as<NoteEvent>();

    clickOn<NoteLayout>(*controller);

    EXPECT_EQ(controller->editor->selectedIDs, std::unordered_set<ID>{noteEvent.notes[0]->id});
}

TEST(SelectionTest, ClickOnThePieceInTheNextMeasureSelectsTheSameNote)
{
    auto document = Document::newDocument();
    auto noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = {3, 4};
    noteEvent->duration = Fraction(1, 2);
    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    note->pitch = {0, 4, NoteStep::C};
    noteEvent->notes.push_back(note);
    document.insertEvent(document.parts[0]->staffs[0]->voices[0], noteEvent);
    document.notify();

    auto controller = test::makeController(std::move(document), {800, 200});
    controller->window->layout();
    auto &rootView = *controller->window->rootView;
    auto &pageView = *rootView.children[0];
    auto &systemView = *pageView.children[0];
    ASSERT_EQ(systemView.children.size(), 3u);

    // The first child of the system view is the header.
    auto center = centerOf<NoteLayout>(*systemView.children[2]);
    ASSERT_TRUE(center);
    // From the coordinates of the system view to those of the root view, which starts at the origin.
    *center += systemView.frame.origin + systemView.offset + pageView.frame.origin + pageView.offset;
    auto hit = rootView.hitTest(*center);
    ASSERT_TRUE(hit && hit->layout && hit->layout->is<NoteLayout>());

    click(*controller, toPixel(*controller->window, *center));

    EXPECT_EQ(controller->editor->selectedIDs, std::unordered_set<ID>{note->id});
}

// A new document has no barlines, so the barline at the end of the measure is made up by the layout.
TEST(SelectionTest, ClickOnBarlineWithoutModelDeselects)
{
    auto controller = makeControllerWithOneNote();
    clickOn<NoteLayout>(*controller);
    ASSERT_FALSE(controller->editor->selectedIDs.empty());

    clickOn<BarlineLayout>(*controller);

    EXPECT_TRUE(controller->editor->selectedIDs.empty());
}

TEST(SelectionTest, ClickOnARestThatFillsAGapDeselects)
{
    auto controller = makeControllerWithOneNote();
    clickOn<NoteLayout>(*controller);
    ASSERT_FALSE(controller->editor->selectedIDs.empty());

    clickOn<RestLayout>(*controller);

    EXPECT_TRUE(controller->editor->selectedIDs.empty());
}

TEST(SelectionTest, ClickOutsideTheScoreDeselects)
{
    auto controller = makeControllerWithOneNote();
    clickOn<NoteLayout>(*controller);
    ASSERT_FALSE(controller->editor->selectedIDs.empty());

    // The top of the window is above every measure.
    click(*controller, {1, 1});

    EXPECT_TRUE(controller->editor->selectedIDs.empty());
}

TEST(SelectionTest, ClickAfterScrollingSelectsTheNoteOnTheSecondPage)
{
    auto controller = test::makeController(Document::newDocument(), {800, 200});
    type(*controller, Key::Num1);
    for (int i = 0; i < 30; ++i) {
        type(*controller, Key::C);
    }
    controller->window->layout();
    auto &window = *controller->window;
    auto &rootView = *window.rootView;
    ASSERT_GE(rootView.children.size(), 2u);
    auto &secondPage = *rootView.children[1];

    window.scrollTo(window.pageFormat.size.height - secondPage.frame.maxY());
    auto center = centerOf<NoteLayout>(secondPage);
    ASSERT_TRUE(center);
    auto pixel = toPixel(window, *center);
    ASSERT_GT(pixel.y, 0);
    ASSERT_LT(pixel.y, window.sizeInPixel.height);
    click(*controller, pixel);

    auto noteID = rootView.hitTest(*center)->layout->as<NoteLayout>().modelID();
    EXPECT_EQ(controller->editor->selectedIDs, std::unordered_set<ID>{noteID});
}
