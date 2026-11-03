#include "core/LayoutPlan.h"
#include "core/Document.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <format>
#include <memory>
#include <ostream>
#include <vector>

namespace {

struct Piece {
    Fraction time;
    NoteValueBase base;
    int dots;
    bool tiedToNext;

    bool operator==(const Piece &other) const = default;
};

void PrintTo(const Piece &piece, std::ostream *os)
{
    *os << "{" << std::format("{}", piece.time) << ", " << std::format("{}", piece.base) << ", " << piece.dots << ", " << piece.tiedToNext << "}";
}

Document documentWith(int count, int unit)
{
    auto document = Document::newDocument();
    auto timeSignature = std::make_shared<TimeSignature>();
    timeSignature->id = ID::generate();
    timeSignature->count = count;
    timeSignature->unit = unit;
    document.setTimeSignature(timeSignature);
    return document;
}

std::shared_ptr<NoteEvent> insertNote(Document &document, Fraction time, NoteValue duration)
{
    auto noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = time;
    noteEvent->duration = duration;

    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    note->pitch = {0, 4, NoteStep::C};
    noteEvent->notes.push_back(note);

    document.insertEvent(document.parts[0]->staffs[0]->voices[0], noteEvent);
    return noteEvent;
}

const VoicePlan &voiceIn(const LayoutPlan &plan, int measureNumber)
{
    return plan.measures.at(measureNumber).parts.at(0).staffs.at(0).voices.at(0);
}

std::vector<Piece> piecesIn(const LayoutPlan &plan, int measureNumber)
{
    std::vector<Piece> pieces;
    for (auto &note : voiceIn(plan, measureNumber).notes) {
        pieces.push_back({note.time, note.duration.base, note.duration.dots, note.tiedToNext});
    }
    return pieces;
}

const NoteValue Quarter = {Fraction(1, 4), NoteValueBase::quarter, 0};
const NoteValue Half = {Fraction(1, 2), NoteValueBase::half, 0};
const NoteValue Whole = {Fraction(1, 1), NoteValueBase::whole, 0};
const NoteValue DottedQuarter = {Fraction(3, 8), NoteValueBase::quarter, 1};
const NoteValue Breve = {Fraction(2, 1), NoteValueBase::breve, 0};

}

TEST(LayoutPlanTest, KeepsAnEventThatFitsInItsMeasure)
{
    auto document = documentWith(4, 4);
    insertNote(document, {0, 1}, DottedQuarter);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(piecesIn(plan, 1), (std::vector<Piece>{{{0, 1}, NoteValueBase::quarter, 1, false}}));
}

TEST(LayoutPlanTest, SplitsANoteAtTheBarline)
{
    auto document = documentWith(4, 4);
    insertNote(document, {3, 4}, Half);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(piecesIn(plan, 1), (std::vector<Piece>{{{3, 4}, NoteValueBase::quarter, 0, true}}));
    EXPECT_EQ(piecesIn(plan, 2), (std::vector<Piece>{{{1, 1}, NoteValueBase::quarter, 0, false}}));
}

TEST(LayoutPlanTest, PiecesKeepTheEventAndItsNotes)
{
    auto document = documentWith(4, 4);
    auto noteEvent = insertNote(document, {3, 4}, Half);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(voiceIn(plan, 1).notes[0].noteEvent, noteEvent);
    EXPECT_EQ(voiceIn(plan, 2).notes[0].noteEvent, noteEvent);
}

TEST(LayoutPlanTest, SplitsANoteOverSeveralMeasures)
{
    auto document = documentWith(4, 4);
    insertNote(document, {1, 2}, Breve);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(piecesIn(plan, 1), (std::vector<Piece>{{{1, 2}, NoteValueBase::half, 0, true}}));
    EXPECT_EQ(piecesIn(plan, 2), (std::vector<Piece>{{{1, 1}, NoteValueBase::whole, 0, true}}));
    EXPECT_EQ(piecesIn(plan, 3), (std::vector<Piece>{{{2, 1}, NoteValueBase::half, 0, false}}));
}

TEST(LayoutPlanTest, UsesADotWhenThePieceFitsOneDottedValue)
{
    auto document = documentWith(4, 4);
    insertNote(document, {1, 4}, Whole);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(piecesIn(plan, 1), (std::vector<Piece>{{{1, 4}, NoteValueBase::half, 1, true}}));
    EXPECT_EQ(piecesIn(plan, 2), (std::vector<Piece>{{{1, 1}, NoteValueBase::quarter, 0, false}}));
}

TEST(LayoutPlanTest, TiesTwoValuesInAMeasureWhenOneDoesNotFit)
{
    auto document = documentWith(4, 4);
    insertNote(document, {3, 8}, Whole);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(piecesIn(plan, 1), (std::vector<Piece>{
                                     {{3, 8}, NoteValueBase::half, 0, true},
                                     {{7, 8}, NoteValueBase::eighth, 0, true},
                                 }));
    EXPECT_EQ(piecesIn(plan, 2), (std::vector<Piece>{{{1, 1}, NoteValueBase::quarter, 1, false}}));
}

TEST(LayoutPlanTest, SplitsAtTheBarlinesOfTheTimeSignature)
{
    auto document = documentWith(3, 4);
    insertNote(document, {1, 2}, Half);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(piecesIn(plan, 1), (std::vector<Piece>{{{1, 2}, NoteValueBase::quarter, 0, true}}));
    EXPECT_EQ(piecesIn(plan, 2), (std::vector<Piece>{{{3, 4}, NoteValueBase::quarter, 0, false}}));
}

TEST(LayoutPlanTest, DoesNotSplitANoteThatEndsAtTheBarline)
{
    auto document = documentWith(4, 4);
    insertNote(document, {3, 4}, Quarter);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(document.measureCount(), 1);
    EXPECT_EQ(piecesIn(plan, 1), (std::vector<Piece>{{{3, 4}, NoteValueBase::quarter, 0, false}}));
}

TEST(LayoutPlanTest, PlansAnEventWithoutNotesAsARest)
{
    auto document = documentWith(4, 4);
    auto noteEvent = insertNote(document, {0, 1}, Half);
    noteEvent->notes.clear();

    auto plan = LayoutPlan::build(document);

    auto &voice = voiceIn(plan, 1);
    EXPECT_TRUE(voice.notes.empty());
    ASSERT_EQ(voice.rests.size(), 1u);
    EXPECT_EQ(voice.rests[0].id, noteEvent->id);
    EXPECT_EQ(voice.rests[0].time, Fraction(0, 1));
    EXPECT_EQ(voice.rests[0].duration.base, NoteValueBase::half);
}

TEST(LayoutPlanTest, SplitsARestAtTheBarlineWithoutATie)
{
    auto document = documentWith(4, 4);
    auto noteEvent = insertNote(document, {3, 4}, Half);
    noteEvent->notes.clear();

    auto plan = LayoutPlan::build(document);

    ASSERT_EQ(voiceIn(plan, 1).rests.size(), 1u);
    ASSERT_EQ(voiceIn(plan, 2).rests.size(), 1u);
    EXPECT_EQ(voiceIn(plan, 2).rests[0].time, Fraction(1, 1));
}
