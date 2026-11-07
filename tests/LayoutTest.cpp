#include "TestSupport.h"

#include "core/Document.h"
#include "core/Layout.h"
#include "core/LayoutContext.h"
#include "core/LayoutInflater.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <ranges>
#include <utility>
#include <vector>

namespace {

constexpr float PageWidth = 80;

void insertNote(Document &document, Fraction time, NoteValue duration)
{
    auto noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = time;
    noteEvent->duration = duration;

    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    note->pitch = {0, 5, NoteStep::C};
    noteEvent->notes.push_back(note);

    document.insertEvent(document.parts[0]->staffs[0]->voices[0], noteEvent);
}

// Twelve measures of quarter notes in 4/4. With `halfAt`, a half note starts there instead of two quarter notes.
Document quarterNotes(std::optional<Fraction> halfAt = std::nullopt)
{
    auto document = Document::newDocument();
    for (int i = 0; i < 12 * 4; ++i) {
        Fraction time(i, 4);
        if (halfAt && time == *halfAt + Fraction(1, 4)) {
            continue;
        }
        if (halfAt && time == *halfAt) {
            insertNote(document, time, {{1, 2}, NoteValueBase::half, 0});
        }
        else {
            insertNote(document, time, {{1, 4}, NoteValueBase::quarter, 0});
        }
    }
    document.notify();
    return document;
}

std::vector<std::shared_ptr<SystemLayout>> systemsOf(Document document)
{
    LayoutInflater inflater;
    inflater.ctx = std::make_shared<LayoutContext>(std::make_shared<const Document>(std::move(document)), test::font());
    auto layout = inflater.inflate({PageWidth, 1000});

    std::vector<std::shared_ptr<SystemLayout>> systems;
    for (auto &child : layout->children) {
        systems.push_back(std::static_pointer_cast<SystemLayout>(child));
    }
    return systems;
}

int firstMeasureOf(const SystemLayout &system)
{
    return system.children[1]->as<MeasureLayout>().measureNumber;
}

}

TEST(LayoutTest, BreaksLinesInOrder)
{
    auto systems = systemsOf(quarterNotes());
    ASSERT_GE(systems.size(), 2u);

    std::vector<int> measureNumbers;
    for (auto &system : systems) {
        EXPECT_TRUE(system->children[0]->is<SystemHeaderLayout>());
        for (auto &child : system->children | std::views::drop(1)) {
            measureNumbers.push_back(child->as<MeasureLayout>().measureNumber);
        }
    }
    EXPECT_EQ(measureNumbers, (std::vector<int>{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}));
}

TEST(LayoutTest, StretchesEveryLineButTheLastToThePageWidth)
{
    auto systems = systemsOf(quarterNotes());
    ASSERT_GE(systems.size(), 2u);

    for (auto &system : systems | std::views::take(systems.size() - 1)) {
        EXPECT_NEAR(system->right(), PageWidth, 0.001);
    }
    EXPECT_LT(systems.back()->right(), PageWidth);
}

TEST(LayoutTest, SplitsATieAtALineBreak)
{
    auto secondLine = firstMeasureOf(*systemsOf(quarterNotes())[1]);

    // A half note on the last beat before the line break, which a tie carries over to the next line.
    // It has the same spacing as the two quarter notes it replaces, so the lines break at the same place.
    Fraction lastBeat(secondLine - 1, 1);
    lastBeat -= Fraction(1, 4);
    auto systems = systemsOf(quarterNotes(lastBeat));
    ASSERT_EQ(firstMeasureOf(*systems[1]), secondLine);

    ASSERT_EQ(systems[0]->ties.size(), 1u);
    ASSERT_EQ(systems[1]->ties.size(), 1u);

    auto &first = systems[0]->ties[0];
    EXPECT_FLOAT_EQ(first.end.x, systems[0]->right());
    EXPECT_FLOAT_EQ(first.end.y, first.start.y);

    auto &second = systems[1]->ties[0];
    EXPECT_FLOAT_EQ(second.start.x, systems[1]->headerRight());
    EXPECT_FLOAT_EQ(second.start.y, second.end.y);
    EXPECT_LT(second.start.x, second.end.x);
}
