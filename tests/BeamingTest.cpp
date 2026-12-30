#include "core/Beaming.h"
#include "core/Document.h"
#include "core/LayoutPlan.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace {

// An event of a rhythm: a note, or a rest with `isRest`.
struct Step {
    Fraction duration;
    bool isRest = false;
};

const Step Quarter = {{1, 4}};
const Step Eighth = {{1, 8}};
const Step DottedEighth = {{3, 16}};
const Step Sixteenth = {{1, 16}};
const Step ThirtySecond = {{1, 32}};
const Step EighthRest = {{1, 8}, true};
const Step SixteenthRest = {{1, 16}, true};

// The notes of the first measure of a rhythm in the given meter.
std::vector<NotePlan> plan(int count, int unit, const std::vector<Step> &steps, const std::vector<TupletGroup> &tuplets = {})
{
    auto document = Document::newDocument();
    document.setTimeSignature(std::make_shared<TimeSignature>(ID::generate(), Fraction(0, 1), static_cast<int16_t>(count), static_cast<int16_t>(unit)));
    auto voice = document.parts[0]->staffs[0]->voices[0];
    for (auto &tuplet : tuplets) {
        document.addTuplet(voice, std::make_shared<TupletGroup>(tuplet));
    }

    Fraction time(0, 1);
    for (auto &step : steps) {
        if (!step.isRest) {
            auto noteEvent = std::make_shared<NoteEvent>();
            noteEvent->id = ID::generate();
            noteEvent->time = time;
            noteEvent->duration = step.duration;
            auto note = std::make_shared<Note>();
            note->id = ID::generate();
            note->pitch = {0, 4, NoteStep::C};
            noteEvent->notes.push_back(note);
            document.insertEvent(voice, noteEvent);
        }
        time += step.duration;
    }
    document.notify();
    return LayoutPlan::build(document).measures.at(1).parts.at(0).staffs.at(0).voices.at(0).notes;
}

TupletGroup tuplet(Fraction time, Fraction duration, int actual, int normal)
{
    return {ID::generate(), time, duration, actual, normal, {}};
}

std::vector<int> beams(const std::vector<NotePlan> &notes)
{
    std::vector<int> beams;
    for (auto &note : notes) {
        beams.push_back(note.beamsToNext);
    }
    return beams;
}

using Beams = std::vector<int>;

}

TEST(BeamingTest, CountsTheBeamsOfANoteValue)
{
    EXPECT_EQ(beamCount(NoteValueBase::half), 0);
    EXPECT_EQ(beamCount(NoteValueBase::quarter), 0);
    EXPECT_EQ(beamCount(NoteValueBase::eighth), 1);
    EXPECT_EQ(beamCount(NoteValueBase::_128th), 5);
}

TEST(BeamingTest, JoinsEighthsInHalfAMeasure)
{
    EXPECT_EQ(beams(plan(4, 4, std::vector(8, Eighth))), (Beams{1, 1, 1, 0, 1, 1, 1, 0}));
    EXPECT_EQ(beams(plan(2, 4, std::vector(4, Eighth))), (Beams{1, 1, 1, 0}));
    EXPECT_EQ(beams(plan(2, 2, std::vector(8, Eighth))), (Beams{1, 1, 1, 0, 1, 1, 1, 0}));
}

TEST(BeamingTest, JoinsByTheBeatWhereShorterNotesAre)
{
    // The other half is still joined over its beats.
    EXPECT_EQ(beams(plan(4, 4, {Eighth, Eighth, Sixteenth, Sixteenth, Eighth, Eighth, Eighth, Eighth, Eighth})), (Beams{1, 0, 2, 1, 0, 1, 1, 1, 0}));
    EXPECT_EQ(beams(plan(2, 4, std::vector(8, Sixteenth))), (Beams{2, 2, 2, 0, 2, 2, 2, 0}));
}

TEST(BeamingTest, JoinsAMeasureOfThreeOnlyWhenItIsAllEighths)
{
    EXPECT_EQ(beams(plan(3, 4, std::vector(6, Eighth))), (Beams{1, 1, 1, 1, 1, 0}));
    // Three eighths from the middle of beat 2 would look like 6/8.
    EXPECT_EQ(beams(plan(3, 4, {{{3, 8}}, Eighth, Eighth, Eighth})), (Beams{0, 0, 1, 0}));
}

TEST(BeamingTest, JoinsTheBeatsOfACompoundMeter)
{
    EXPECT_EQ(beams(plan(6, 8, std::vector(6, Eighth))), (Beams{1, 1, 0, 1, 1, 0}));
    EXPECT_EQ(beams(plan(6, 8, std::vector(12, Sixteenth))), (Beams{2, 2, 2, 2, 2, 0, 2, 2, 2, 2, 2, 0}));
    EXPECT_EQ(beams(plan(3, 8, std::vector(3, Eighth))), (Beams{1, 1, 0}));
}

TEST(BeamingTest, GroupsTheUnitsOfOtherMeters)
{
    EXPECT_EQ(beams(plan(5, 8, std::vector(5, Eighth))), (Beams{1, 1, 0, 1, 0}));
    EXPECT_EQ(beams(plan(7, 8, std::vector(7, Eighth))), (Beams{1, 0, 1, 0, 1, 1, 0}));
    EXPECT_EQ(beams(plan(4, 8, std::vector(4, Eighth))), (Beams{1, 0, 1, 0}));
}

TEST(BeamingTest, BreaksAtRestsAndLongerNotes)
{
    EXPECT_EQ(beams(plan(4, 4, {Eighth, EighthRest, Eighth, Eighth, Eighth, Quarter, Eighth})), (Beams{0, 1, 0, 0, 0, 0}));
    EXPECT_EQ(beams(plan(1, 4, {Sixteenth, SixteenthRest, Sixteenth, Sixteenth})), (Beams{0, 2, 0}));
}

TEST(BeamingTest, BreaksTheInnerBeamsOf32ndsAtTheEighths)
{
    EXPECT_EQ(beams(plan(1, 4, std::vector(8, ThirtySecond))), (Beams{3, 3, 3, 1, 3, 3, 3, 0}));
    EXPECT_EQ(beams(plan(1, 4, {Sixteenth, Sixteenth, Sixteenth, ThirtySecond, ThirtySecond})), (Beams{2, 1, 2, 3, 0}));
}

TEST(BeamingTest, PointsHooksToTheirBeat)
{
    auto after = plan(1, 4, {DottedEighth, Sixteenth});
    EXPECT_EQ(beams(after), (Beams{1, 0}));
    EXPECT_FALSE(after[1].hookForward);

    auto before = plan(1, 4, {Sixteenth, DottedEighth});
    EXPECT_TRUE(before[0].hookForward);

    auto inside = plan(6, 8, {DottedEighth, Sixteenth, Eighth});
    EXPECT_EQ(beams(inside), (Beams{1, 1, 0}));
    EXPECT_FALSE(inside[1].hookForward);
}

TEST(BeamingTest, KeepsATupletOfABeatApart)
{
    const Step EighthOfTriplet = {{1, 12}};
    auto notes = plan(2, 4, {EighthOfTriplet, EighthOfTriplet, EighthOfTriplet, Eighth, Eighth}, {tuplet({0, 1}, {1, 4}, 3, 2)});
    EXPECT_EQ(beams(notes), (Beams{1, 1, 0, 1, 0}));
}

TEST(BeamingTest, JoinsALongTupletByItsQuarters)
{
    // Six eighths in the time of a half note, written as three quarters in the time of two.
    EXPECT_EQ(beams(plan(2, 4, std::vector(6, Step{{1, 12}}), {tuplet({0, 1}, {1, 2}, 3, 2)})), (Beams{1, 0, 1, 0, 1, 0}));
}

TEST(BeamingTest, JoinsAShortTupletToItsBeatWithOneBeam)
{
    const Step SixteenthOfTriplet = {{1, 24}};
    auto notes = plan(1, 4, {Sixteenth, Sixteenth, SixteenthOfTriplet, SixteenthOfTriplet, SixteenthOfTriplet}, {tuplet({1, 8}, {1, 8}, 3, 2)});
    EXPECT_EQ(beams(notes), (Beams{2, 1, 2, 2, 0}));
}
