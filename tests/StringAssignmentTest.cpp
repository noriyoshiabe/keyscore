#include "core/StringAssignment.h"

#include "core/Document.h"
#include "core/Tuning.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <optional>
#include <vector>

namespace {

std::vector<std::optional<TabPosition>> assign(const std::vector<Pitch> &pitches, float handPosition = 0)
{
    std::vector<StringNote> notes;
    for (auto &pitch : pitches) {
        notes.push_back({pitch, false, std::nullopt});
    }
    return assignStrings(GuitarTuning.tuning, notes, handPosition);
}

using Tabs = std::vector<std::optional<TabPosition>>;

}

TEST(StringAssignmentTest, OpenStringsComeFirst)
{
    EXPECT_EQ(assign({{0, 5, NoteStep::E}}), (Tabs{TabPosition{1, 0}}));
    EXPECT_EQ(assign({{0, 4, NoteStep::B}}, 7), (Tabs{TabPosition{2, 0}}));
}

TEST(StringAssignmentTest, NotesStayNearTheHand)
{
    EXPECT_EQ(assign({{0, 4, NoteStep::C}}), (Tabs{TabPosition{5, 3}}));
    EXPECT_EQ(assign({{0, 4, NoteStep::E}}, 7), (Tabs{TabPosition{5, 7}}));
    EXPECT_EQ(assign({{0, 5, NoteStep::C}}, 9), (Tabs{TabPosition{4, 10}}));
    EXPECT_EQ(assign({{0, 5, NoteStep::A}}, 15), (Tabs{TabPosition{3, 14}}));
}

TEST(StringAssignmentTest, ChordTakesTheSmallestSpan)
{
    // C major in the first position.
    EXPECT_EQ(assign({{0, 4, NoteStep::C}, {0, 4, NoteStep::E}, {0, 4, NoteStep::G}, {0, 5, NoteStep::C}, {0, 5, NoteStep::E}}),
              (Tabs{TabPosition{5, 3}, TabPosition{4, 2}, TabPosition{3, 0}, TabPosition{2, 1}, TabPosition{1, 0}}));
    // A power chord on B at the seventh fret.
    EXPECT_EQ(assign({{0, 3, NoteStep::B}, {1, 4, NoteStep::F}}, 7), (Tabs{TabPosition{6, 7}, TabPosition{5, 9}}));
}

TEST(StringAssignmentTest, NotesThatKeepTheirPlacesTakeTheirStrings)
{
    std::vector<StringNote> notes = {{{0, 4, NoteStep::E}, true, TabPosition{5, 7}}, {{0, 4, NoteStep::A}, false, std::nullopt}};
    EXPECT_EQ(assignStrings(GuitarTuning.tuning, notes, 0), (Tabs{TabPosition{5, 7}, TabPosition{4, 7}}));
}

TEST(StringAssignmentTest, NotesWithoutAStringGetNone)
{
    EXPECT_EQ(assign({{0, 2, NoteStep::C}}), (Tabs{std::nullopt}));

    // Seven notes on six strings.
    auto tabs = assign({{0, 3, NoteStep::E}, {0, 3, NoteStep::A}, {0, 4, NoteStep::D}, {0, 4, NoteStep::G}, {0, 4, NoteStep::B}, {0, 5, NoteStep::E}, {0, 5, NoteStep::G}});
    EXPECT_EQ(std::ranges::count_if(tabs, [](auto &tab) { return !tab; }), 1);
}
