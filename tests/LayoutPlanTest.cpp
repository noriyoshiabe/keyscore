#include "core/LayoutPlan.h"
#include "core/Document.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <algorithm>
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

// GoogleTest finds PrintTo by argument-dependent lookup inside its templates.
// The compiler sees the call, but clangd reports the function as unused.
[[maybe_unused]] void PrintTo(const Piece &piece, std::ostream *os)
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
    noteEvent->duration = duration.time;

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

struct FillerRest {
    Fraction time;
    Fraction length;
    NoteValueBase base;

    bool operator==(const FillerRest &other) const = default;
};

[[maybe_unused]] void PrintTo(const FillerRest &rest, std::ostream *os)
{
    *os << "{" << std::format("{}, {}, {}", rest.time, rest.length, rest.base) << "}";
}

std::vector<RestPlan> restsOf(const VoicePlan &voice, ID id)
{
    std::vector<RestPlan> rests;
    for (auto &rest : voice.rests) {
        if (rest.id == id) {
            rests.push_back(rest);
        }
    }
    std::ranges::sort(rests, {}, &RestPlan::time);
    return rests;
}

std::vector<FillerRest> restsIn(const VoicePlan &voice)
{
    std::vector<FillerRest> result;
    for (auto &rest : restsOf(voice, ID::zero())) {
        result.push_back({rest.time, rest.duration.time, rest.duration.base});
    }
    return result;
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
    insertNote(document, {0, 1}, {Fraction(5, 8), NoteValueBase::half, 0});

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(piecesIn(plan, 1), (std::vector<Piece>{
                                     {{0, 1}, NoteValueBase::half, 0, true},
                                     {{1, 2}, NoteValueBase::eighth, 0, false},
                                 }));
}

TEST(LayoutPlanTest, KeepsANoteFromABeatToABeatAcrossTheMiddle)
{
    auto document = documentWith(4, 4);
    insertNote(document, {1, 4}, Half);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(piecesIn(plan, 1), (std::vector<Piece>{{{1, 4}, NoteValueBase::half, 0, false}}));
}

TEST(LayoutPlanTest, SplitsANoteFromABeatThatEndsInABeatAtTheMiddle)
{
    auto document = documentWith(4, 4);
    insertNote(document, {0, 1}, DottedQuarter);
    insertNote(document, {1, 4}, DottedQuarter);

    auto plan = LayoutPlan::build(document);

    // The first dotted quarter crosses beat 2 only, and the second one would hide beat 3.
    EXPECT_EQ(piecesIn(plan, 1), (std::vector<Piece>{
                                     {{0, 1}, NoteValueBase::quarter, 1, false},
                                     {{1, 4}, NoteValueBase::quarter, 0, true},
                                     {{1, 2}, NoteValueBase::eighth, 0, false},
                                 }));
}

TEST(LayoutPlanTest, SplitsANoteFromTheMiddleOfABeatAtTheNextBeat)
{
    auto document = documentWith(4, 4);
    insertNote(document, {3, 8}, Whole);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(piecesIn(plan, 1), (std::vector<Piece>{
                                     {{3, 8}, NoteValueBase::eighth, 0, true},
                                     {{1, 2}, NoteValueBase::half, 0, true},
                                 }));
    EXPECT_EQ(piecesIn(plan, 2), (std::vector<Piece>{{{1, 1}, NoteValueBase::quarter, 1, false}}));
}

TEST(LayoutPlanTest, KeepsTheQuarterOfEighthQuarterEighthInHalfAMeasure)
{
    auto document = documentWith(4, 4);
    insertNote(document, {1, 8}, Quarter);
    insertNote(document, {5, 8}, Quarter);
    // Across the middle of the measure, it is split.
    insertNote(document, {11, 8}, Quarter);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(piecesIn(plan, 1), (std::vector<Piece>{
                                     {{1, 8}, NoteValueBase::quarter, 0, false},
                                     {{5, 8}, NoteValueBase::quarter, 0, false},
                                 }));
    EXPECT_EQ(piecesIn(plan, 2), (std::vector<Piece>{
                                     {{11, 8}, NoteValueBase::eighth, 0, true},
                                     {{3, 2}, NoteValueBase::eighth, 0, false},
                                 }));
}

TEST(LayoutPlanTest, ShowsTheBeatsOfACompoundMeter)
{
    auto document = documentWith(6, 8);
    // A quarter from the third eighth crosses the second beat.
    insertNote(document, {1, 4}, Quarter);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(piecesIn(plan, 1), (std::vector<Piece>{
                                     {{1, 4}, NoteValueBase::eighth, 0, true},
                                     {{3, 8}, NoteValueBase::eighth, 0, false},
                                 }));
    // A quarter rest from the start of a beat, and two eighth rests for the last two eighths of a beat.
    EXPECT_EQ(restsIn(voiceIn(plan, 1)), (std::vector<FillerRest>{
                                             {{0, 1}, {1, 4}, NoteValueBase::quarter},
                                             {{1, 2}, {1, 8}, NoteValueBase::eighth},
                                             {{5, 8}, {1, 8}, NoteValueBase::eighth},
                                         }));
}

TEST(LayoutPlanTest, FillsEachBeatOfACompoundMeterWithADottedRest)
{
    auto document = documentWith(12, 8);
    insertNote(document, {9, 8}, DottedQuarter);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(restsIn(voiceIn(plan, 1)), (std::vector<FillerRest>{
                                             {{0, 1}, {3, 8}, NoteValueBase::quarter},
                                             {{3, 8}, {3, 8}, NoteValueBase::quarter},
                                             {{3, 4}, {3, 8}, NoteValueBase::quarter},
                                         }));
}

TEST(LayoutPlanTest, FillsTwoBeatsOfThreeWithTwoRests)
{
    auto document = documentWith(3, 4);
    insertNote(document, {1, 2}, Quarter);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(restsIn(voiceIn(plan, 1)), (std::vector<FillerRest>{
                                             {{0, 1}, {1, 4}, NoteValueBase::quarter},
                                             {{1, 4}, {1, 4}, NoteValueBase::quarter},
                                         }));
}

TEST(LayoutPlanTest, ShowsTheMiddleOfAMeasureWithRests)
{
    auto document = documentWith(4, 4);
    insertNote(document, {0, 1}, Quarter);
    insertNote(document, {3, 4}, Quarter);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(restsIn(voiceIn(plan, 1)), (std::vector<FillerRest>{
                                             {{1, 4}, {1, 4}, NoteValueBase::quarter},
                                             {{1, 2}, {1, 4}, NoteValueBase::quarter},
                                         }));
}

TEST(LayoutPlanTest, UsesADottedRestInsideABeat)
{
    auto document = documentWith(2, 4);
    insertNote(document, {3, 16}, {Fraction(1, 16), NoteValueBase::_16th, 0});
    insertNote(document, {1, 4}, Quarter);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(restsIn(voiceIn(plan, 1)), (std::vector<FillerRest>{{{0, 1}, {3, 16}, NoteValueBase::eighth}}));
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

    auto rests = restsOf(voice, noteEvent->id);
    ASSERT_EQ(rests.size(), 1u);
    EXPECT_EQ(rests[0].time, Fraction(0, 1));
    EXPECT_EQ(rests[0].duration.base, NoteValueBase::half);
}

TEST(LayoutPlanTest, SplitsARestAtTheBarlineWithoutATie)
{
    auto document = documentWith(4, 4);
    auto noteEvent = insertNote(document, {3, 4}, Half);
    noteEvent->notes.clear();

    auto plan = LayoutPlan::build(document);

    ASSERT_EQ(restsOf(voiceIn(plan, 1), noteEvent->id).size(), 1u);
    auto rests = restsOf(voiceIn(plan, 2), noteEvent->id);
    ASSERT_EQ(rests.size(), 1u);
    EXPECT_EQ(rests[0].time, Fraction(1, 1));
}

TEST(LayoutPlanTest, FillsAnEmptyMeasureWithAWholeRest)
{
    auto document = documentWith(4, 4);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(restsIn(voiceIn(plan, 1)), (std::vector<FillerRest>{{{0, 1}, {1, 1}, NoteValueBase::whole}}));
}

TEST(LayoutPlanTest, AWholeRestFillsAnEmptyMeasureOfAnyLength)
{
    auto document = documentWith(3, 4);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(restsIn(voiceIn(plan, 1)), (std::vector<FillerRest>{{{0, 1}, {3, 4}, NoteValueBase::whole}}));
}

TEST(LayoutPlanTest, FillsTheEndOfAMeasure)
{
    auto document = documentWith(4, 4);
    insertNote(document, {0, 1}, Quarter);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(restsIn(voiceIn(plan, 1)), (std::vector<FillerRest>{
                                             {{1, 4}, {1, 4}, NoteValueBase::quarter},
                                             {{1, 2}, {1, 2}, NoteValueBase::half},
                                         }));
}

TEST(LayoutPlanTest, FillsTheStartOfAMeasure)
{
    auto document = documentWith(4, 4);
    insertNote(document, {3, 4}, Quarter);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(restsIn(voiceIn(plan, 1)), (std::vector<FillerRest>{
                                             {{0, 1}, {1, 2}, NoteValueBase::half},
                                             {{1, 2}, {1, 4}, NoteValueBase::quarter},
                                         }));
}

TEST(LayoutPlanTest, FillsAnEmptyMeasureBetweenNotes)
{
    auto document = documentWith(4, 4);
    insertNote(document, {0, 1}, Whole);
    insertNote(document, {2, 1}, Whole);

    auto plan = LayoutPlan::build(document);

    EXPECT_TRUE(voiceIn(plan, 1).rests.empty());
    EXPECT_EQ(restsIn(voiceIn(plan, 2)), (std::vector<FillerRest>{{{1, 1}, {1, 1}, NoteValueBase::whole}}));
    EXPECT_TRUE(voiceIn(plan, 3).rests.empty());
}

TEST(LayoutPlanTest, DoesNotFillWhatASplitNoteCovers)
{
    auto document = documentWith(4, 4);
    insertNote(document, {3, 4}, Half);

    auto plan = LayoutPlan::build(document);

    EXPECT_EQ(restsIn(voiceIn(plan, 2)), (std::vector<FillerRest>{
                                             {{5, 4}, {1, 4}, NoteValueBase::quarter},
                                             {{3, 2}, {1, 2}, NoteValueBase::half},
                                         }));
}

TEST(LayoutPlanTest, FillsLaterVoicesOnlyWhereTheyHaveEvents)
{
    auto document = documentWith(4, 4);
    auto staff = document.parts[0]->staffs[0];
    auto secondVoice = staff->voices[1];

    insertNote(document, {0, 1}, Whole);
    insertNote(document, {1, 1}, Whole);

    auto noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = {3, 2};
    noteEvent->duration = Half.time;
    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    note->pitch = {0, 4, NoteStep::C};
    noteEvent->notes.push_back(note);
    document.insertEvent(secondVoice, noteEvent);

    auto plan = LayoutPlan::build(document);
    auto &voices = plan.measures.at(1).parts.at(0).staffs.at(0).voices;
    EXPECT_TRUE(voices.at(1).rests.empty());

    auto &voicesInSecond = plan.measures.at(2).parts.at(0).staffs.at(0).voices;
    EXPECT_EQ(restsIn(voicesInSecond.at(1)), (std::vector<FillerRest>{{{1, 1}, {1, 2}, NoteValueBase::half}}));
}

TEST(LayoutPlanTest, PutsAClefChangeAtABarlineBeforeTheBarline)
{
    auto document = documentWith(4, 4);
    auto staff = document.parts[0]->staffs[0];
    insertNote(document, {1, 1}, Whole);
    auto atBarline = std::make_shared<ClefEvent>(ID::generate(), Fraction(1, 1), ClefSign::F, 2);
    auto inMeasure = std::make_shared<ClefEvent>(ID::generate(), Fraction(3, 2), ClefSign::G, -2);
    document.setClef(staff, atBarline);
    document.setClef(staff, inMeasure);

    auto plan = LayoutPlan::build(document);
    auto clefEventsIn = [&](int measureNumber) {
        return plan.measures.at(measureNumber).parts.at(0).staffs.at(0).clefEvents;
    };

    // The clef of a new document at the start of the piece is only in the system header.
    EXPECT_EQ(clefEventsIn(1), (std::vector<std::shared_ptr<const ClefEvent>>{atBarline}));
    EXPECT_EQ(clefEventsIn(2), (std::vector<std::shared_ptr<const ClefEvent>>{inMeasure}));
}

TEST(LayoutPlanTest, FillsGapsInATupletWithItsNoteValues)
{
    auto document = documentWith(4, 4);
    auto voice = document.parts[0]->staffs[0]->voices[0];
    document.addTuplet(voice, std::make_shared<TupletGroup>(ID::generate(), Fraction(1, 4), Fraction(1, 4), 3, 2));
    insertNote(document, {1, 4}, {{1, 12}, NoteValueBase::eighth, 0});

    auto plan = LayoutPlan::build(document);

    // Two eighths of the triplet after its first note, then the usual rests.
    EXPECT_EQ(restsIn(voiceIn(plan, 1)), (std::vector<FillerRest>{
                                             {{0, 1}, {1, 4}, NoteValueBase::quarter},
                                             {{1, 3}, {1, 12}, NoteValueBase::eighth},
                                             {{5, 12}, {1, 12}, NoteValueBase::eighth},
                                             {{1, 2}, {1, 2}, NoteValueBase::half},
                                         }));
}

TEST(LayoutPlanTest, SplitsANoteInATupletIntoNoteValuesOfTheTuplet)
{
    auto document = documentWith(4, 4);
    auto voice = document.parts[0]->staffs[0]->voices[0];
    document.addTuplet(voice, std::make_shared<TupletGroup>(ID::generate(), Fraction(7, 8), Fraction(1, 4), 3, 2));
    insertNote(document, {23, 24}, {{1, 12}, NoteValueBase::eighth, 0});

    auto plan = LayoutPlan::build(document);

    // An eighth of a triplet over the barline: two 16ths of the triplet, tied.
    EXPECT_EQ(piecesIn(plan, 1), (std::vector<Piece>{{{23, 24}, NoteValueBase::_16th, 0, true}}));
    EXPECT_EQ(piecesIn(plan, 2), (std::vector<Piece>{{{1, 1}, NoteValueBase::_16th, 0, false}}));
    EXPECT_EQ(voiceIn(plan, 2).notes[0].duration.time, Fraction(1, 24));
}
