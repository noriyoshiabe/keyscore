#include "core/Editor.h"
#include "core/Cursor.h"
#include "core/Document.h"
#include "core/Instrument.h"
#include "core/PitchSpelling.h"
#include "core/Tuning.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace {

std::shared_ptr<Editor> makeEditor()
{
    auto editor = std::make_shared<Editor>();
    editor->document = std::make_shared<Document>(Document::newDocument());
    editor->noteValue({{1, 4}, NoteValueBase::quarter, 0});
    return editor;
}

// Enters the pitch in the octave of the staff.
void enter(Editor &editor, NoteStep step, int alter = 0)
{
    editor.note(semitones({static_cast<int16_t>(alter), static_cast<int16_t>(editor.octave()), step}));
}

std::vector<Pitch> pitches(const Voice &voice)
{
    std::vector<Pitch> result;
    for (auto &[time, event] : voice.events) {
        result.push_back(event->as<NoteEvent>().notes[0]->pitch);
    }
    return result;
}

std::vector<NoteStep> steps(const Voice &voice)
{
    std::vector<NoteStep> result;
    for (auto &[time, event] : voice.events) {
        result.push_back(event->as<NoteEvent>().notes[0]->pitch.step);
    }
    return result;
}

}

TEST(EditorTest, NoteInsertsAndUndoRemovesTheGap)
{
    auto editor = std::make_shared<Editor>();
    editor->document = std::make_shared<Document>(Document::newDocument());
    auto &voice = *editor->document->parts[0]->staffs[0]->voices[0];

    editor->noteValue({{1, 4}, NoteValueBase::quarter, 0});
    enter(*editor, NoteStep::C);
    enter(*editor, NoteStep::D);

    editor->cursor.time = {1, 4};
    enter(*editor, NoteStep::E);

    EXPECT_EQ(steps(voice), (std::vector{NoteStep::C, NoteStep::E, NoteStep::D}));
    EXPECT_EQ(voice.events.rbegin()->first, Fraction(1, 2));
    EXPECT_EQ(editor->cursor.time, Fraction(1, 2));

    editor->undo();

    EXPECT_EQ(steps(voice), (std::vector{NoteStep::C, NoteStep::D}));
    EXPECT_EQ(voice.events.rbegin()->first, Fraction(1, 4));
    EXPECT_EQ(editor->cursor.time, Fraction(1, 4));
}

TEST(EditorTest, ChordDescribesItsNotesAndPlace)
{
    auto editor = makeEditor();
    editor->cursor.time = {1, 2};
    editor->beginChord(semitones({0, 4, NoteStep::B}));
    editor->addToChord(semitones({1, 4, NoteStep::D}));

    EXPECT_EQ(editor->openChord->description(), "Chord B4 D#4, 1/4, at part 1, staff 1, voice 1, time 1/2");
}

TEST(EditorTest, NoteEntersTheOctaveOfTheStaff)
{
    auto editor = makeEditor();
    auto &voice = *editor->cursorVoice();

    for (auto step : {NoteStep::C, NoteStep::E, NoteStep::G, NoteStep::B, NoteStep::A, NoteStep::F}) {
        enter(*editor, step);
    }

    for (auto &pitch : pitches(voice)) {
        EXPECT_EQ(pitch.octave, 4);
    }
}

TEST(EditorTest, MoveOctaveStaysForTheLaterNotes)
{
    auto editor = makeEditor();

    // The example in docs/input.md: B4, C5, D5.
    enter(*editor, NoteStep::B);
    editor->moveOctave(1);
    enter(*editor, NoteStep::C);
    enter(*editor, NoteStep::D);

    std::vector<int> octaves;
    for (auto &pitch : pitches(*editor->cursorVoice())) {
        octaves.push_back(pitch.octave);
    }
    EXPECT_EQ(octaves, (std::vector{4, 5, 5}));
    EXPECT_EQ(editor->octave(), 5);
}

TEST(EditorTest, EachStaffHasItsOwnOctave)
{
    auto editor = makeEditor();
    auto part = editor->document->parts[0];
    auto bass = std::make_shared<Staff>();
    bass->id = ID::generate();
    editor->document->addStaff(part, bass);
    editor->document->setClef(bass, std::make_shared<ClefEvent>(ID::generate(), Fraction(0, 1), ClefSign::F, 2));

    editor->moveOctave(1);
    editor->cursor.staff = 1;

    EXPECT_EQ(editor->octave(), 3);

    editor->cursor.staff = 0;

    EXPECT_EQ(editor->octave(), 5);
}

TEST(EditorTest, MoveOctaveLeavesTheNotesEntered)
{
    auto editor = makeEditor();

    enter(*editor, NoteStep::B);
    editor->moveOctave(-1);

    EXPECT_EQ(pitches(*editor->cursorVoice())[0].octave, 4);
    EXPECT_FALSE(editor->canRedo());
}

TEST(EditorTest, MovePitchByOctaveKeepsTheSpelling)
{
    auto editor = makeEditor();
    editor->document->setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(0, 1), -1));

    enter(*editor, NoteStep::B, -1);
    editor->movePitch(-1, PitchStep::Octave);

    auto pitch = pitches(*editor->cursorVoice())[0];
    EXPECT_EQ(pitch, (Pitch{-1, 3, NoteStep::B}));

    editor->undo();

    EXPECT_EQ(pitches(*editor->cursorVoice())[0].octave, 4);
}

TEST(EditorTest, MovePitchMovesTheChordBeforeTheCursorBySemitones)
{
    auto editor = makeEditor();

    enter(*editor, NoteStep::C);
    editor->movePitch(1, PitchStep::Semitone);

    auto pitch = pitches(*editor->cursorVoice())[0];
    EXPECT_EQ(pitch.step, NoteStep::C);
    EXPECT_EQ(pitch.alter, 1);

    editor->movePitch(1, PitchStep::Semitone);

    pitch = pitches(*editor->cursorVoice())[0];
    EXPECT_EQ(pitch.step, NoteStep::D);
    EXPECT_EQ(pitch.alter, 0);

    editor->movePitch(-1, PitchStep::Semitone);

    pitch = pitches(*editor->cursorVoice())[0];
    EXPECT_EQ(pitch.step, NoteStep::D);
    EXPECT_EQ(pitch.alter, -1);
}

TEST(EditorTest, MovePitchDownFromTheKeyGivesANatural)
{
    auto editor = makeEditor();
    editor->document->setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(0, 1), 1));

    enter(*editor, NoteStep::F, 1);
    editor->movePitch(-1, PitchStep::Semitone);

    auto pitch = pitches(*editor->cursorVoice())[0];
    EXPECT_EQ(pitch.step, NoteStep::F);
    EXPECT_EQ(pitch.alter, 0);
}

TEST(EditorTest, MovePitchActsOnTheSelection)
{
    auto editor = makeEditor();
    enter(*editor, NoteStep::C);
    enter(*editor, NoteStep::E);
    auto &voice = *editor->cursorVoice();

    editor->select(voice.events.begin()->second->id);
    editor->movePitch(-1, PitchStep::Semitone);

    auto result = pitches(voice);
    EXPECT_EQ(result[0].step, NoteStep::B);
    EXPECT_EQ(result[0].octave, 3);
    EXPECT_EQ(result[1].step, NoteStep::E);
}

TEST(EditorTest, OctaveFollowsTheClefByDefault)
{
    auto editor = makeEditor();
    auto staff = editor->cursorStaff();
    editor->document->setClef(staff, std::make_shared<ClefEvent>(ID::generate(), Fraction(0, 1), ClefSign::F, 2));

    enter(*editor, NoteStep::C);

    EXPECT_EQ(pitches(*editor->cursorVoice())[0].octave, 3);
}

TEST(EditorTest, NoteTakesTheSpellingOfTheKey)
{
    auto editor = makeEditor();
    editor->document->setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(0, 1), -2));

    enter(*editor, NoteStep::A, 1);
    enter(*editor, NoteStep::G);

    EXPECT_EQ(pitches(*editor->cursorVoice()), (std::vector{Pitch{-1, 4, NoteStep::B}, Pitch{0, 4, NoteStep::G}}));
}

TEST(EditorTest, NoteGoesToTheVoiceAtTheCursor)
{
    auto editor = makeEditor();
    auto staff = editor->cursorStaff();
    auto otherVoice = staff->voices[1];

    editor->cursor.voice = 1;
    editor->cursor.time = {1, 2};
    enter(*editor, NoteStep::C);

    EXPECT_TRUE(staff->voices[0]->events.empty());
    ASSERT_EQ(otherVoice->events.size(), 1u);
    EXPECT_EQ(otherVoice->events.begin()->first, Fraction(1, 2));

    editor->undo();

    EXPECT_TRUE(otherVoice->events.empty());
    EXPECT_EQ(editor->cursor, (Cursor{.voice = 1, .time = {1, 2}}));
}

TEST(EditorTest, RepeatedPitchMovesAreOneUndoStep)
{
    auto editor = makeEditor();
    enter(*editor, NoteStep::C);

    editor->movePitch(1, PitchStep::Semitone);
    editor->movePitch(1, PitchStep::Semitone);
    editor->movePitch(1, PitchStep::Octave);

    auto pitch = pitches(*editor->cursorVoice())[0];
    EXPECT_EQ(pitch.step, NoteStep::D);
    EXPECT_EQ(pitch.octave, 5);

    editor->undo();

    pitch = pitches(*editor->cursorVoice())[0];
    EXPECT_EQ(pitch.step, NoteStep::C);
    EXPECT_EQ(pitch.octave, 4);

    editor->redo();

    EXPECT_EQ(pitches(*editor->cursorVoice())[0].step, NoteStep::D);
}

TEST(EditorTest, PitchMovesOfOtherNotesAreSeparateUndoSteps)
{
    auto editor = makeEditor();
    enter(*editor, NoteStep::C);
    enter(*editor, NoteStep::E);
    auto &voice = *editor->cursorVoice();

    editor->movePitch(1, PitchStep::Semitone);
    editor->select(voice.events.begin()->second->id);
    editor->movePitch(1, PitchStep::Semitone);
    editor->undo();

    auto result = pitches(voice);
    EXPECT_EQ(result[0].alter, 0);
    EXPECT_EQ(result[1].step, NoteStep::F);
}

TEST(EditorTest, MoveCursorByEventStopsAtEventsAndTheRestsInGaps)
{
    auto editor = makeEditor();
    // A quarter, then a gap over the barline, then a half over the next barline.
    enter(*editor, NoteStep::C);
    editor->cursor.time = {7, 4};
    editor->noteValue({{1, 2}, NoteValueBase::half, 0});
    enter(*editor, NoteStep::D);
    editor->cursor.time = Fraction::zero();

    std::vector<Fraction> stops;
    for (int i = 0; i < 9; ++i) {
        editor->moveCursorByEvent(1);
        stops.push_back(editor->cursor.time);
    }
    // The rests are a quarter and a half, a half and a quarter, and a quarter and a half.
    // The barline at 2 is inside the half, and the piece ends at 3.
    EXPECT_EQ(stops, (std::vector<Fraction>{{1, 4}, {1, 2}, {1, 1}, {3, 2}, {7, 4}, {9, 4}, {5, 2}, {3, 1}, {3, 1}}));

    editor->moveCursorByEvent(-1);
    editor->moveCursorByEvent(-1);

    EXPECT_EQ(editor->cursor.time, Fraction(9, 4));
}

TEST(EditorTest, MoveCursorByMeasure)
{
    auto editor = makeEditor();
    editor->noteValue({{1, 1}, NoteValueBase::whole, 0});
    enter(*editor, NoteStep::C);
    enter(*editor, NoteStep::D);
    editor->cursor.time = {5, 4};

    editor->moveCursorByMeasure(-1);
    EXPECT_EQ(editor->cursor.time, Fraction(1, 1));
    editor->moveCursorByMeasure(-1);
    EXPECT_EQ(editor->cursor.time, Fraction(0, 1));
    editor->moveCursorByMeasure(-1);
    EXPECT_EQ(editor->cursor.time, Fraction(0, 1));

    editor->moveCursorByMeasure(1);
    editor->moveCursorByMeasure(1);
    editor->moveCursorByMeasure(1);
    EXPECT_EQ(editor->cursor.time, Fraction(2, 1));
}

TEST(EditorTest, DeletingAChordRemovesTheTiesToIt)
{
    auto editor = makeEditor();
    enter(*editor, NoteStep::C);
    enter(*editor, NoteStep::C);
    // A tie on some notes of a chord, or over the edge of a tuplet, is a tie between two events, as MNX can have.
    auto &first = editor->cursorVoice()->events.begin()->second->as<NoteEvent>();
    editor->document->setTied(first.notes[0], true);

    editor->deleteBefore();

    EXPECT_FALSE(first.notes[0]->tied);

    editor->undo();

    EXPECT_TRUE(first.notes[0]->tied);
}

TEST(EditorTest, ModifiedFollowsTheUndoHistoryFromTheLastSave)
{
    auto editor = makeEditor();
    EXPECT_FALSE(editor->isModified());

    enter(*editor, NoteStep::C);
    EXPECT_TRUE(editor->isModified());

    editor->markSaved();
    EXPECT_FALSE(editor->isModified());

    enter(*editor, NoteStep::D);
    EXPECT_TRUE(editor->isModified());

    editor->undo();
    EXPECT_FALSE(editor->isModified());

    editor->undo();
    EXPECT_TRUE(editor->isModified());

    editor->redo();
    EXPECT_FALSE(editor->isModified());
}

TEST(EditorTest, PitchMoveAfterASaveIsAnotherUndoStep)
{
    auto editor = makeEditor();
    enter(*editor, NoteStep::C);
    editor->movePitch(1, PitchStep::Semitone);
    editor->markSaved();

    editor->movePitch(1, PitchStep::Semitone);
    EXPECT_TRUE(editor->isModified());

    editor->undo();
    EXPECT_FALSE(editor->isModified());
    EXPECT_EQ(pitches(*editor->cursorVoice())[0].alter, 1);
}

TEST(EditorTest, CycleNotationGivesThePartTheGuitarTuning)
{
    auto editor = makeEditor();
    auto &part = *editor->document->parts[0];
    auto &staff = *part.staffs[0];

    editor->cycleNotation();
    EXPECT_EQ(staff.notation, StaffNotation::Both);
    EXPECT_EQ(part.tuning, GuitarTuning.tuning);
    EXPECT_EQ(part.octaveTransposition, -1);
    EXPECT_TRUE(editor->isModified());

    editor->cycleNotation();
    EXPECT_EQ(staff.notation, StaffNotation::Tab);
    editor->cycleNotation();
    EXPECT_EQ(staff.notation, StaffNotation::Standard);
    // The part keeps the tuning that it got.
    EXPECT_EQ(part.tuning, GuitarTuning.tuning);

    editor->undo();
    editor->undo();
    editor->undo();
    EXPECT_EQ(staff.notation, StaffNotation::Standard);
    EXPECT_TRUE(part.tuning.empty());
    EXPECT_EQ(part.octaveTransposition, 0);
    EXPECT_FALSE(editor->isModified());
}

TEST(EditorTest, CycleNotationGivesTheNotesStrings)
{
    auto editor = makeEditor();
    enter(*editor, NoteStep::C);
    enter(*editor, NoteStep::G);
    auto &voice = *editor->cursorVoice();

    editor->cycleNotation();
    std::vector<std::optional<TabPosition>> tabs;
    for (auto &[time, event] : voice.events) {
        tabs.push_back(event->as<NoteEvent>().notes[0]->tab);
    }
    EXPECT_EQ(tabs, (std::vector<std::optional<TabPosition>>{TabPosition{5, 3}, TabPosition{3, 0}}));

    editor->undo();
    for (auto &[time, event] : voice.events) {
        EXPECT_FALSE(event->as<NoteEvent>().notes[0]->tab);
    }
}

TEST(EditorTest, CycleNotationKeepsATuning)
{
    auto editor = makeEditor();
    auto part = editor->document->parts[0];
    editor->document->setTuning(part, Bass4Tuning.tuning);

    editor->cycleNotation();
    EXPECT_EQ(part->tuning, Bass4Tuning.tuning);
    EXPECT_EQ(part->octaveTransposition, 0);

    editor->undo();
    EXPECT_EQ(part->tuning, Bass4Tuning.tuning);
}

TEST(EditorTest, AddPartPutsItNextToThePartOfTheCursor)
{
    auto editor = makeEditor();
    auto &parts = editor->document->parts;
    auto first = parts[0];
    enter(*editor, NoteStep::C);

    editor->addPart(Guitar, 1);
    ASSERT_EQ(parts.size(), 2u);
    auto guitar = parts[1];
    EXPECT_EQ(guitar->name, "Guitar");
    EXPECT_EQ(guitar->tuning, GuitarTuning.tuning);
    EXPECT_EQ(guitar->octaveTransposition, -1);
    EXPECT_EQ(guitar->staffs[0]->notation, StaffNotation::Both);
    EXPECT_EQ(editor->cursor, (Cursor{.part = 1, .time = {1, 4}}));

    editor->addPart(Keyboard, -1);
    ASSERT_EQ(parts.size(), 3u);
    EXPECT_EQ(parts[0], first);
    EXPECT_EQ(parts[2], guitar);
    ASSERT_EQ(parts[1]->staffs.size(), 2u);
    EXPECT_EQ(parts[1]->staffs[1]->clefEvents.begin()->second->sign, ClefSign::F);
    EXPECT_EQ(editor->cursor.part, 1);

    // The notes entered in a new part come back with it.
    enter(*editor, NoteStep::D);
    editor->undo();
    editor->undo();
    EXPECT_EQ(parts, (std::vector{first, guitar}));
    EXPECT_EQ(editor->cursor.part, 1);
    editor->redo();
    editor->redo();
    EXPECT_EQ(steps(*parts[1]->staffs[0]->voices[0]), std::vector{NoteStep::D});
}

TEST(EditorTest, RemovePartKeepsTheMeasures)
{
    auto editor = makeEditor();
    auto &document = *editor->document;
    EXPECT_FALSE(editor->removePart());

    editor->addPart(Vocals, 1);
    editor->noteValue({{1, 1}, NoteValueBase::whole, 0});
    enter(*editor, NoteStep::C);
    enter(*editor, NoteStep::D);
    editor->select(editor->cursorVoice()->events.begin()->second->id);
    auto cursor = editor->cursor;
    ASSERT_EQ(document.measureCount(), 2);

    EXPECT_TRUE(editor->removePart());
    EXPECT_EQ(document.parts.size(), 1u);
    EXPECT_EQ(document.measureCount(), 2);
    EXPECT_EQ(editor->cursor.part, 0);
    EXPECT_TRUE(editor->selectedIDs.empty());

    editor->undo();
    EXPECT_EQ(document.parts.size(), 2u);
    EXPECT_EQ(document.minimumMeasureCount(), 1);
    EXPECT_EQ(editor->cursor, cursor);
    EXPECT_EQ(editor->selectedIDs.size(), 1u);
}

TEST(EditorTest, MovePartTakesTheCursorAlong)
{
    auto editor = makeEditor();
    auto &parts = editor->document->parts;
    auto first = parts[0];
    editor->addPart(Vocals, 1);
    auto vocals = parts[1];

    editor->movePart(-1);
    EXPECT_EQ(parts, (std::vector{vocals, first}));
    EXPECT_EQ(editor->cursor.part, 0);
    // Nothing is above.
    editor->movePart(-1);
    EXPECT_EQ(parts, (std::vector{vocals, first}));

    editor->undo();
    EXPECT_EQ(parts, (std::vector{first, vocals}));
    EXPECT_EQ(editor->cursor.part, 1);
}

TEST(EditorTest, SetInstrumentGivesTheNotesStringsAndUndoTakesThemBack)
{
    auto editor = makeEditor();
    auto &part = *editor->document->parts[0];
    enter(*editor, NoteStep::C);
    enter(*editor, NoteStep::G);
    auto tabs = [&] {
        std::vector<std::optional<TabPosition>> result;
        for (auto &[time, event] : part.staffs[0]->voices[0]->events) {
            result.push_back(event->as<NoteEvent>().notes[0]->tab);
        }
        return result;
    };
    using Tabs = std::vector<std::optional<TabPosition>>;

    EXPECT_TRUE(editor->setInstrument(Guitar));
    EXPECT_EQ(part.name, "Guitar");
    EXPECT_EQ(part.staffs[0]->notation, StaffNotation::Both);
    EXPECT_EQ(tabs(), (Tabs{TabPosition{5, 3}, TabPosition{3, 0}}));

    // The instrument that the part already has adds no undo step.
    EXPECT_TRUE(editor->setInstrument(Guitar));
    editor->undo();
    EXPECT_EQ(part.name, "");
    EXPECT_TRUE(part.tuning.empty());
    EXPECT_EQ(part.octaveTransposition, 0);
    EXPECT_EQ(part.staffs[0]->notation, StaffNotation::Standard);
    EXPECT_EQ(tabs(), (Tabs{std::nullopt, std::nullopt}));
}

TEST(EditorTest, ATuningKeepsThePitchesAndTheStringsThatPlayThem)
{
    auto editor = makeEditor();
    auto &part = *editor->document->parts[0];
    ASSERT_TRUE(editor->setInstrument(Guitar));
    editor->document->setNotation(part.staffs[0], StaffNotation::Tab);
    editor->cursor.string = 6;
    ASSERT_TRUE(editor->beginFretChord(3));
    editor->finishChord();
    auto &note = *editor->chordBeforeCursor()->notes[0];
    auto pitch = note.pitch;

    EXPECT_TRUE(editor->setInstrument(GuitarDropD));
    EXPECT_EQ(note.pitch, pitch);
    EXPECT_EQ(note.tab, (TabPosition{6, 5}));
    // The notation chosen for the staff stays.
    EXPECT_EQ(part.staffs[0]->notation, StaffNotation::Tab);

    EXPECT_TRUE(editor->setInstrument(Vocals));
    EXPECT_FALSE(note.tab);
    EXPECT_EQ(part.staffs[0]->notation, StaffNotation::Standard);

    editor->undo();
    EXPECT_EQ(note.tab, (TabPosition{6, 5}));
}

TEST(EditorTest, SetInstrumentAddsAndRemovesStaves)
{
    auto editor = makeEditor();
    auto &part = *editor->document->parts[0];
    ASSERT_TRUE(editor->setInstrument(Keyboard));
    ASSERT_EQ(part.staffs.size(), 2u);
    auto bassStaff = part.staffs[1];

    editor->moveCursorToRow(1);
    enter(*editor, NoteStep::C);
    EXPECT_FALSE(editor->setInstrument(Vocals));
    EXPECT_EQ(part.staffs.size(), 2u);

    editor->undo();
    EXPECT_TRUE(editor->setInstrument(Vocals));
    EXPECT_EQ(part.staffs.size(), 1u);
    EXPECT_EQ(editor->cursor.staff, 0);

    editor->undo();
    EXPECT_EQ(part.staffs.size(), 2u);
    EXPECT_EQ(part.staffs[1], bassStaff);
    EXPECT_EQ(editor->cursor.staff, 1);
}
