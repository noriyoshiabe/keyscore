#include "TestSupport.h"

#include "core/Controller.h"
#include "core/Document.h"
#include "core/Event.h"
#include "core/Tuning.h"
#include "core/Type.h"

#include <QString>
#include <gtest/gtest.h>

#include <cstdint>
#include <initializer_list>
#include <memory>
#include <string>
#include <utility>

namespace {

void type(Controller &controller, test::Press key, KeyModifier modifier = KeyModifier::None)
{
    controller.window->dispatchKeyEvent(key.event(KeyEventType::Down, modifier));
    controller.window->dispatchKeyEvent(key.event(KeyEventType::Up, modifier));
}

void insertNote(Document &document, std::shared_ptr<Voice> voice, Fraction time, NoteValue duration, NoteStep step, int octave)
{
    auto noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = time;
    noteEvent->duration = duration.time;

    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    note->pitch = {0, static_cast<int16_t>(octave), step};
    noteEvent->notes.push_back(note);

    document.insertEvent(voice, noteEvent);
}

void insertChord(Document &document, std::shared_ptr<Voice> voice, Fraction time, NoteValue duration, std::initializer_list<Pitch> pitches)
{
    auto noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = time;
    noteEvent->duration = duration.time;

    for (auto &pitch : pitches) {
        auto note = std::make_shared<Note>();
        note->id = ID::generate();
        note->pitch = pitch;
        noteEvent->notes.push_back(note);
    }

    document.insertEvent(voice, noteEvent);
}

void insertQuarterNote(Document &document, std::shared_ptr<Voice> voice, Fraction time, NoteStep step, int octave)
{
    insertNote(document, voice, time, {{1, 4}, NoteValueBase::quarter, 0}, step, octave);
}

struct TabNote {
    Pitch pitch;
    int string;
    int fret;
};

void insertTabChord(Document &document, std::shared_ptr<Voice> voice, Fraction time, NoteValue duration, std::initializer_list<TabNote> notes)
{
    auto noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = time;
    noteEvent->duration = duration.time;

    for (auto &tabNote : notes) {
        auto note = std::make_shared<Note>();
        note->id = ID::generate();
        note->pitch = tabNote.pitch;
        note->tab = TabPosition{tabNote.string, tabNote.fret};
        noteEvent->notes.push_back(note);
    }

    document.insertEvent(voice, noteEvent);
}

// A treble and a bass staff in a key with `fifths`.
Document documentInKey(int fifths)
{
    auto document = Document::newDocument();
    auto part = document.parts[0];

    auto bass = std::make_shared<Staff>();
    bass->id = ID::generate();
    document.addStaff(part, bass);
    document.setClef(bass, std::make_shared<ClefEvent>(ID::generate(), Fraction(0, 1), ClefSign::F, 2));

    document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(0, 1), static_cast<int16_t>(fifths)));
    document.notify();
    return document;
}

// Saving and reading back the document of the controller saves the same MNX again.
void expectSameMNXAfterSaving(Controller &controller)
{
    auto reloaded = test::reloaded(*controller.document);
    ASSERT_TRUE(reloaded) << reloaded.error();
    EXPECT_EQ(test::mnx(*reloaded), test::mnx(*controller.document));
}

// Saving and reading back the document of the controller gives the same document.
void expectSameDocumentAfterSaving(Controller &controller)
{
    expectSameMNXAfterSaving(controller);

    auto reloaded = test::reloaded(*controller.document);
    ASSERT_TRUE(reloaded) << reloaded.error();
    EXPECT_EQ(test::describe(*reloaded), test::describe(*controller.document));
}

// Saving and reading back the document of the controller also draws the same snapshot.
void expectSameAfterSaving(Controller &controller, const QString &name)
{
    expectSameDocumentAfterSaving(controller);

    auto reloaded = test::reloaded(*controller.document);
    ASSERT_TRUE(reloaded) << reloaded.error();
    auto reloadedController = test::makeController(std::move(*reloaded), controller.window->sizeInPixel);
    EXPECT_TRUE(test::matchesSnapshot(*reloadedController, name));
}

}

TEST(SnapshotTest, KeyboardInput)
{
    auto controller = test::makeController(Document::newDocument(), {800, 200});

    type(*controller, Key::Num4);
    for (auto key : {test::NoteC, test::NoteD, test::NoteE, test::NoteF}) {
        type(*controller, key);
    }
    type(*controller, Key::Num2);
    type(*controller, test::NoteG);
    type(*controller, test::NoteA);
    type(*controller, Key::Num8);
    type(*controller, test::NoteB);
    type(*controller, test::NoteC);

    EXPECT_TRUE(test::matchesSnapshot(*controller, "keyboard-input"));
    // The cursor and the selection are drawn, and a document read back has neither.
    expectSameDocumentAfterSaving(*controller);
}

TEST(SnapshotTest, SlurInput)
{
    auto controller = test::makeController(Document::newDocument(), {800, 200});

    // C, D and E under one slur, D twice as one half note, and the slur to the cursor while slur is on.
    type(*controller, Key::Num4);
    type(*controller, Key::Enter);
    type(*controller, Key::S, KeyModifier::Shift);
    for (auto key : {test::NoteC, test::NoteD, test::NoteD, test::NoteE, test::NoteF}) {
        type(*controller, key);
    }

    EXPECT_TRUE(test::matchesSnapshot(*controller, "slur-input"));
    // The cursor and the selection are drawn, and a document read back has neither.
    expectSameDocumentAfterSaving(*controller);
}

TEST(SnapshotTest, BarlineInput)
{
    auto controller = test::makeController(Document::newDocument(), {800, 200});

    // A double barline after measure 1, and a final barline at the end.
    for (auto key : {Key::Space, Key::Space, Key::Space}) {
        type(*controller, key);
    }
    type(*controller, Key::Home, KeyModifier::Control);
    type(*controller, Key::B, KeyModifier::Shift);
    type(*controller, Key::D);
    type(*controller, Key::Enter);
    type(*controller, Key::End, KeyModifier::Control);
    type(*controller, Key::B, KeyModifier::Shift);
    type(*controller, Key::F);
    type(*controller, Key::Enter);

    EXPECT_TRUE(test::matchesSnapshot(*controller, "barline-input"));
    expectSameDocumentAfterSaving(*controller);
}

// The x of the cursor, the line drawn in its color.
float cursorX(Controller &controller)
{
    auto svg = test::svg(controller);
    auto line = svg.find("stroke=\"#0066ff\"");
    auto start = svg.rfind("x1=\"", line);
    if (line == std::string::npos || start == std::string::npos) {
        ADD_FAILURE() << "no cursor";
        return 0;
    }
    return std::stof(svg.substr(start + 4));
}

TEST(SnapshotTest, CursorMovesOnEveryEntryUpToTheEndOfTheMeasure)
{
    struct Case {
        Key value;
        test::Press entry;
        int count;
    };
    // Eighth and 16th notes, and eighth and quarter rests, each filling one measure.
    for (auto [value, entry, count] : {Case{Key::Num8, test::NoteC, 8}, Case{Key::Num1, test::NoteC, 16}, Case{Key::Num8, Key::Space, 8}, Case{Key::Num4, Key::Space, 4}}) {
        auto controller = test::makeController(Document::newDocument(), {800, 200});
        type(*controller, value);
        if (value == Key::Num1) {
            type(*controller, Key::Num6);
        }
        type(*controller, Key::Enter);

        auto x = cursorX(*controller);
        for (int i = 0; i < count; ++i) {
            type(*controller, entry);
            auto next = cursorX(*controller);
            EXPECT_LT(x, next) << "entry " << i + 1 << " of " << count;
            x = next;
        }
    }
}

TEST(SnapshotTest, RestInputInAnEmptyMeasure)
{
    auto controller = test::makeController(Document::newDocument(), {800, 200});

    // The measure is still drawn with a whole rest, and the cursor moves an eighth of the way into it.
    for (auto key : {Key::Num8, Key::Space}) {
        type(*controller, key);
    }

    EXPECT_TRUE(test::matchesSnapshot(*controller, "rest-input-in-an-empty-measure"));
}

TEST(SnapshotTest, RestInputAfterANote)
{
    auto controller = test::makeController(Document::newDocument(), {800, 200});

    // After a quarter and an eighth rest, the cursor is halfway in the quarter rest that is drawn from beat 2.
    for (test::Press key : std::initializer_list<test::Press>{Key::Num4, Key::Enter, test::NoteC, Key::Num8, Key::Space}) {
        type(*controller, key);
    }

    EXPECT_TRUE(test::matchesSnapshot(*controller, "rest-input-after-a-note"));
}

TEST(SnapshotTest, UndoRestoresPreviousState)
{
    auto controller = test::makeController(Document::newDocument(), {800, 200});

    type(*controller, Key::Num4);
    type(*controller, test::NoteC);
    type(*controller, test::NoteD);
    type(*controller, Key::Z, KeyModifier::Control);

    EXPECT_TRUE(test::matchesSnapshot(*controller, "undo"));
    // The cursor and the selection are drawn, and a document read back has neither.
    expectSameDocumentAfterSaving(*controller);
}

TEST(SnapshotTest, ClefsAndLedgerLines)
{
    auto document = Document::newDocument();
    auto staff = document.parts[0]->staffs[0];
    auto voice = staff->voices[0];

    // Treble: middle C, A5 and C6 have 1, 1 and 2 ledger lines. B4 is on the middle line.
    insertQuarterNote(document, voice, {0, 4}, NoteStep::C, 4);
    insertQuarterNote(document, voice, {1, 4}, NoteStep::B, 4);
    insertQuarterNote(document, voice, {2, 4}, NoteStep::A, 5);
    insertQuarterNote(document, voice, {3, 4}, NoteStep::C, 6);

    // Bass: middle C, D3 on the middle line, E2 and C2 with 1 and 2 ledger lines.
    document.setClef(staff, std::make_shared<ClefEvent>(ID::generate(), Fraction(1, 1), ClefSign::F, 2));
    insertQuarterNote(document, voice, {4, 4}, NoteStep::C, 4);
    insertQuarterNote(document, voice, {5, 4}, NoteStep::D, 3);
    insertQuarterNote(document, voice, {6, 4}, NoteStep::E, 2);
    insertQuarterNote(document, voice, {7, 4}, NoteStep::C, 2);

    // Alto: middle C on the middle line, G5 with 3 ledger lines, D3 and B2 with 1 and 2.
    document.setClef(staff, std::make_shared<ClefEvent>(ID::generate(), Fraction(2, 1), ClefSign::C, 0));
    insertQuarterNote(document, voice, {8, 4}, NoteStep::C, 4);
    insertQuarterNote(document, voice, {9, 4}, NoteStep::G, 5);
    insertQuarterNote(document, voice, {10, 4}, NoteStep::D, 3);
    insertQuarterNote(document, voice, {11, 4}, NoteStep::B, 2);
    document.notify();

    auto controller = test::makeController(std::move(document), {800, 200});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "clefs-and-ledger-lines"));
    expectSameAfterSaving(*controller, "clefs-and-ledger-lines");
}

TEST(SnapshotTest, TiedNotes)
{
    auto document = Document::newDocument();
    auto staff = document.parts[0]->staffs[0];
    auto voice = staff->voices[0];

    constexpr auto Eighth = NoteValueBase::eighth;
    insertNote(document, voice, {0, 1}, {{1, 8}, Eighth, 0}, NoteStep::C, 5);
    insertNote(document, voice, {1, 8}, {{1, 4}, NoteValueBase::quarter, 0}, NoteStep::D, 5);

    // A half and an eighth tied within the measure, then a dotted quarter over the barline.
    insertNote(document, voice, {3, 8}, {{1, 1}, NoteValueBase::whole, 0}, NoteStep::G, 4);

    insertNote(document, voice, {11, 8}, {{3, 8}, NoteValueBase::quarter, 1}, NoteStep::E, 5);

    // Middle C over a change to the bass clef, so the two pieces stand at different heights.
    document.setClef(staff, std::make_shared<ClefEvent>(ID::generate(), Fraction(2, 1), ClefSign::F, 2));
    insertNote(document, voice, {7, 4}, {{1, 2}, NoteValueBase::half, 0}, NoteStep::C, 4);
    insertNote(document, voice, {9, 4}, {{3, 4}, NoteValueBase::half, 1}, NoteStep::F, 3);
    document.notify();

    auto controller = test::makeController(std::move(document), {800, 200});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "tied-notes"));
    expectSameAfterSaving(*controller, "tied-notes");
}

TEST(SnapshotTest, Accidentals)
{
    auto document = Document::newDocument();
    auto voice = document.parts[0]->staffs[0]->voices[0];
    const NoteValue Quarter = {{1, 4}, NoteValueBase::quarter, 0};

    // A sharp, then a natural that cancels it, then the same pitch with no accidental.
    insertChord(document, voice, {0, 1}, Quarter, {{1, 4, NoteStep::F}});
    insertChord(document, voice, {1, 4}, Quarter, {{0, 4, NoteStep::F}});
    insertChord(document, voice, {1, 2}, Quarter, {{0, 4, NoteStep::F}});
    // A double sharp, and a double flat on a ledger line.
    insertChord(document, voice, {3, 4}, {{1, 8}, NoteValueBase::eighth, 0}, {{2, 5, NoteStep::F}});
    insertChord(document, voice, {7, 8}, {{1, 8}, NoteValueBase::eighth, 0}, {{-2, 3, NoteStep::B}});
    // A chord whose accidentals are closer than a seventh, so they stand in two columns.
    insertChord(document, voice, {1, 1}, Quarter, {{1, 4, NoteStep::C}, {-1, 4, NoteStep::E}, {1, 4, NoteStep::G}, {0, 5, NoteStep::C}});
    // A sharp tied over the barline, which keeps no accidental after it.
    insertChord(document, voice, {7, 4}, {{1, 2}, NoteValueBase::half, 0}, {{1, 4, NoteStep::G}});
    document.notify();

    auto controller = test::makeController(std::move(document), {800, 300});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "accidentals"));
    expectSameAfterSaving(*controller, "accidentals");
}

TEST(SnapshotTest, TiesInTheDocument)
{
    auto document = Document::newDocument();
    auto voice = document.parts[0]->staffs[0]->voices[0];
    const NoteValue Quarter = {{1, 4}, NoteValueBase::quarter, 0};
    const NoteValue Half = {{1, 2}, NoteValueBase::half, 0};
    auto tie = [](const NoteEvent &noteEvent, int index) { noteEvent.notes[index]->tied = true; };

    // C and G of a chord tied to the next chord, and E not.
    insertChord(document, voice, {0, 1}, Quarter, {{0, 4, NoteStep::C}, {0, 4, NoteStep::E}, {0, 4, NoteStep::G}});
    insertChord(document, voice, {1, 4}, Quarter, {{0, 4, NoteStep::C}, {0, 4, NoteStep::E}, {0, 4, NoteStep::G}});
    tie(voice->events.begin()->second->as<NoteEvent>(), 0);
    tie(voice->events.begin()->second->as<NoteEvent>(), 2);
    // A sharp tied over the barline, which keeps no accidental after it.
    insertChord(document, voice, {1, 2}, Half, {{1, 4, NoteStep::F}});
    insertChord(document, voice, {1, 1}, Quarter, {{1, 4, NoteStep::F}});
    tie(voice->events.find(Fraction(1, 2))->second->as<NoteEvent>(), 0);
    // A tie to a rest, which has no note to reach, and a tie to another pitch.
    insertChord(document, voice, {5, 4}, Quarter, {{0, 5, NoteStep::C}});
    insertChord(document, voice, {7, 4}, Quarter, {{0, 5, NoteStep::C}});
    insertChord(document, voice, {2, 1}, Quarter, {{0, 5, NoteStep::D}});
    tie(voice->events.find(Fraction(5, 4))->second->as<NoteEvent>(), 0);
    tie(voice->events.find(Fraction(7, 4))->second->as<NoteEvent>(), 0);
    document.notify();

    auto controller = test::makeController(std::move(document), {800, 200});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "ties-in-the-document"));
    // The document has ties that are not kept: a tie in every note, which is read back as one event, and ties to a rest and to another pitch, which are not drawn or saved.
    expectSameMNXAfterSaving(*controller);
}

TEST(SnapshotTest, Slurs)
{
    auto document = Document::newDocument();
    auto voice = document.parts[0]->staffs[0]->voices[0];

    // A scale up and down over six measures, so the line breaks after measure 3.
    static constexpr NoteStep Steps[] = {NoteStep::C, NoteStep::D, NoteStep::E, NoteStep::F, NoteStep::G, NoteStep::A, NoteStep::B};
    for (int i = 0; i < 6 * 4; ++i) {
        auto step = i % 14 < 7 ? i % 7 : 6 - i % 7;
        insertQuarterNote(document, voice, {i, 4}, Steps[step], 4);
    }
    auto idAt = [&](Fraction time) { return voice->events.find(time)->second->id; };
    auto slur = [&](Fraction start, ID end) {
        document.addSlur(voice, std::make_shared<Slur>(ID::generate(), idAt(start), end));
    };

    // From a low note to a high one in a measure, over a barline, over the line break, and to an event that is not there.
    slur({0, 1}, idAt({3, 4}));
    slur({5, 4}, idAt({2, 1}));
    slur({11, 4}, idAt({13, 4}));
    slur({7, 2}, ID::generate());
    document.notify();

    auto controller = test::makeController(std::move(document), {800, 400});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "slurs"));
    // The slur to an event that is not there is not drawn, so it is not saved.
    expectSameMNXAfterSaving(*controller);
}

TEST(SnapshotTest, StemDirections)
{
    auto document = Document::newDocument();
    auto voice1 = document.parts[0]->staffs[0]->voices[0];
    auto voice2 = document.parts[0]->staffs[0]->voices[1];
    const NoteValue Eighth = {{1, 8}, NoteValueBase::eighth, 0};
    const NoteValue Quarter = {{1, 4}, NoteValueBase::quarter, 0};
    const NoteValue Half = {{1, 2}, NoteValueBase::half, 0};
    auto slur = [&](const std::shared_ptr<Voice> &voice, Fraction start, Fraction end) {
        document.addSlur(voice, std::make_shared<Slur>(ID::generate(), voice->events.find(start)->second->id, voice->events.find(end)->second->id));
    };

    // One voice: a chord below the middle line, one above it, one as far above as below, and notes on ledger lines.
    insertChord(document, voice1, {0, 1}, Quarter, {{0, 4, NoteStep::C}, {0, 4, NoteStep::E}, {0, 4, NoteStep::G}});
    insertChord(document, voice1, {1, 4}, Quarter, {{0, 4, NoteStep::G}, {0, 4, NoteStep::B}, {0, 5, NoteStep::D}});
    insertChord(document, voice1, {1, 2}, Quarter, {{0, 4, NoteStep::E}, {0, 5, NoteStep::C}});
    insertChord(document, voice1, {3, 4}, Eighth, {{0, 6, NoteStep::C}});
    insertChord(document, voice1, {7, 8}, Eighth, {{0, 3, NoteStep::A}});

    // Two voices: voice 1 up and voice 2 down, with their ties and slurs on the side of the stems.
    // The C from the middle of the first beat is split at the second beat, with a tie.
    insertChord(document, voice1, {1, 1}, Eighth, {{0, 5, NoteStep::C}});
    insertChord(document, voice1, {9, 8}, {{3, 8}, NoteValueBase::quarter, 1}, {{0, 5, NoteStep::C}});
    insertChord(document, voice1, {3, 2}, Quarter, {{0, 5, NoteStep::C}});
    insertChord(document, voice1, {7, 4}, Quarter, {{0, 4, NoteStep::B}});
    insertChord(document, voice2, {1, 1}, Quarter, {{0, 4, NoteStep::A}});
    insertChord(document, voice2, {5, 4}, Quarter, {{0, 4, NoteStep::G}});
    insertChord(document, voice2, {3, 2}, Half, {{0, 4, NoteStep::F}});
    slur(voice2, {1, 1}, {3, 2});

    // One voice again: a tie above stems down, and a slur over mixed stems above them.
    insertChord(document, voice1, {2, 1}, Eighth, {{0, 5, NoteStep::C}});
    insertChord(document, voice1, {17, 8}, {{3, 8}, NoteValueBase::quarter, 1}, {{0, 5, NoteStep::C}});
    insertChord(document, voice1, {5, 2}, Quarter, {{0, 4, NoteStep::A}});
    insertChord(document, voice1, {11, 4}, Quarter, {{0, 4, NoteStep::G}});
    slur(voice1, {17, 8}, {11, 4});
    document.notify();

    auto controller = test::makeController(std::move(document), {800, 200});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "stem-directions"));
    expectSameAfterSaving(*controller, "stem-directions");
}

TEST(SnapshotTest, Beams)
{
    auto document = Document::newDocument();
    auto voice1 = document.parts[0]->staffs[0]->voices[0];
    auto voice2 = document.parts[0]->staffs[0]->voices[1];
    const NoteValue Eighth = {{1, 8}, NoteValueBase::eighth, 0};
    const NoteValue DottedEighth = {{3, 16}, NoteValueBase::eighth, 1};
    const NoteValue Sixteenth = {{1, 16}, NoteValueBase::_16th, 0};
    const NoteValue ThirtySecond = {{1, 32}, NoteValueBase::_32nd, 0};
    Fraction time(0, 1);
    auto add = [&](NoteValue duration, std::initializer_list<Pitch> pitches) {
        insertChord(document, voice1, time, duration, pitches);
        time += duration.time;
    };

    // Measure 1: eighths going up, and a wide leap down, which slants no more than the usual limit.
    add(Eighth, {{0, 4, NoteStep::C}});
    add(Eighth, {{0, 4, NoteStep::D}});
    add(Eighth, {{0, 4, NoteStep::E}});
    add(Eighth, {{0, 4, NoteStep::F}});
    add(Eighth, {{0, 5, NoteStep::G}});
    add(Eighth, {{0, 5, NoteStep::E}});
    add(Eighth, {{0, 5, NoteStep::C}});
    add(Eighth, {{0, 4, NoteStep::A}});

    // Measure 2: hooks on both sides, and an inner note close to the beam, which makes it flat.
    add(DottedEighth, {{0, 4, NoteStep::A}});
    add(Sixteenth, {{0, 4, NoteStep::G}});
    add(Sixteenth, {{0, 5, NoteStep::D}});
    add(Eighth, {{0, 5, NoteStep::E}});
    add(Sixteenth, {{0, 5, NoteStep::D}});
    add(Eighth, {{0, 4, NoteStep::D}});
    add(Sixteenth, {{0, 4, NoteStep::G}});
    add(Sixteenth, {{0, 4, NoteStep::E}});
    add(Eighth, {{0, 6, NoteStep::C}});
    add(Eighth, {{0, 6, NoteStep::E}});

    // Measure 3: 32nds with their inner beams broken at the eighth, chords, and accidentals.
    for (auto step : {NoteStep::C, NoteStep::D, NoteStep::E, NoteStep::F, NoteStep::G, NoteStep::F, NoteStep::E, NoteStep::D}) {
        add(ThirtySecond, {{0, 4, step}});
    }
    add(Eighth, {{0, 4, NoteStep::C}, {0, 4, NoteStep::E}, {0, 4, NoteStep::G}});
    add(Eighth, {{0, 4, NoteStep::D}, {1, 4, NoteStep::F}, {0, 4, NoteStep::A}});
    for (auto step : {NoteStep::C, NoteStep::D, NoteStep::C, NoteStep::D, NoteStep::C, NoteStep::D, NoteStep::C, NoteStep::D}) {
        add(Sixteenth, {{0, 5, step}});
    }

    // Measure 4: two voices, with their beams on either side.
    for (int i = 0; i < 8; ++i) {
        add(Eighth, {{0, 5, i % 2 ? NoteStep::E : NoteStep::C}});
        insertChord(document, voice2, Fraction(3, 1) + Fraction(i, 8), Eighth, {{0, 4, i % 2 ? NoteStep::F : NoteStep::A}});
    }
    document.notify();

    auto controller = test::makeController(std::move(document), {1600, 600});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "beams"));
    expectSameAfterSaving(*controller, "beams");
}

TEST(SnapshotTest, ShortNotes)
{
    // Notes with flags on both sides, which beams do not join over the rests, and 64ths and 128ths side by side, on ledger lines too.
    auto document = Document::newDocument();
    auto voice = document.parts[0]->staffs[0]->voices[0];
    const NoteValue ThirtySecond = {{1, 32}, NoteValueBase::_32nd, 0};
    const NoteValue SixtyFourth = {{1, 64}, NoteValueBase::_64th, 0};
    const NoteValue HundredTwentyEighth = {{1, 128}, NoteValueBase::_128th, 0};
    for (int i = 0; i < 4; ++i) {
        insertNote(document, voice, Fraction(i, 16), ThirtySecond, NoteStep::D, 5);
        insertNote(document, voice, Fraction(1, 4) + Fraction(i, 16), ThirtySecond, NoteStep::F, 4);
    }
    for (int i = 0; i < 8; ++i) {
        insertNote(document, voice, Fraction(1, 2) + Fraction(i, 64), SixtyFourth, NoteStep::A, 4);
        insertNote(document, voice, Fraction(5, 8) + Fraction(i, 128), HundredTwentyEighth, NoteStep::A, 5);
        insertNote(document, voice, Fraction(3, 4) + Fraction(i, 64), SixtyFourth, NoteStep::C, 6);
    }
    document.notify();

    auto controller = test::makeController(std::move(document), {1600, 300});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "short-notes"));
    expectSameAfterSaving(*controller, "short-notes");
}

TEST(SnapshotTest, Tuplets)
{
    auto document = Document::newDocument();
    auto voice = document.parts[0]->staffs[0]->voices[0];
    auto tuplet = [&](Fraction time, Fraction duration, int actual, int normal) {
        document.addTuplet(voice, std::make_shared<TupletGroup>(ID::generate(), time, duration, actual, normal));
    };
    const NoteValue EighthOfTriplet = {{1, 12}, NoteValueBase::eighth, 0};

    // Three eighths of a triplet, and a quarter and an eighth of another.
    tuplet({0, 1}, {1, 4}, 3, 2);
    insertNote(document, voice, {0, 1}, EighthOfTriplet, NoteStep::C, 5);
    insertNote(document, voice, {1, 12}, EighthOfTriplet, NoteStep::D, 5);
    insertNote(document, voice, {1, 6}, EighthOfTriplet, NoteStep::E, 5);
    tuplet({1, 4}, {1, 4}, 3, 2);
    insertNote(document, voice, {1, 4}, {{1, 6}, NoteValueBase::quarter, 0}, NoteStep::F, 5);
    insertNote(document, voice, {5, 12}, EighthOfTriplet, NoteStep::G, 5);
    // A triplet with one note, whose empty rest is drawn as rests of the triplet.
    tuplet({1, 2}, {1, 4}, 3, 2);
    insertNote(document, voice, {1, 2}, EighthOfTriplet, NoteStep::A, 4);
    // A quintuplet of 16ths over the barline.
    tuplet({7, 8}, {1, 4}, 5, 4);
    for (int i = 0; i < 5; ++i) {
        insertNote(document, voice, Fraction(7, 8) + Fraction(i, 20), {{1, 20}, NoteValueBase::_16th, 0}, NoteStep::B, 4);
    }
    document.notify();

    auto controller = test::makeController(std::move(document), {800, 200});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "tuplets"));
    // The quintuplet over the barline comes back as one tuplet in each measure, which is drawn with two brackets.
    // So only the MNX saved again is the same.
    expectSameMNXAfterSaving(*controller);
}

TEST(SnapshotTest, EmptyDocument)
{
    auto controller = test::makeController(Document::newDocument(), {800, 200});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "empty-document"));
    expectSameAfterSaving(*controller, "empty-document");
}

TEST(SnapshotTest, RestsFillGaps)
{
    auto document = Document::newDocument();
    auto voice = document.parts[0]->staffs[0]->voices[0];

    // An empty start of a measure, an empty measure, and an empty end of a measure down to an eighth rest.
    insertQuarterNote(document, voice, {3, 4}, NoteStep::C, 5);
    insertNote(document, voice, {2, 1}, {{1, 8}, NoteValueBase::eighth, 0}, NoteStep::D, 5);
    document.notify();

    auto controller = test::makeController(std::move(document), {800, 200});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "rests-fill-gaps"));
    expectSameAfterSaving(*controller, "rests-fill-gaps");
}

TEST(SnapshotTest, KeySignatureWithSharps)
{
    auto controller = test::makeController(documentInKey(7), {800, 250});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "key-signature-sharps"));
    expectSameAfterSaving(*controller, "key-signature-sharps");
}

TEST(SnapshotTest, KeySignatureWithFlats)
{
    auto controller = test::makeController(documentInKey(-7), {800, 250});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "key-signature-flats"));
    expectSameAfterSaving(*controller, "key-signature-flats");
}

TEST(SnapshotTest, KeyChanges)
{
    auto document = documentInKey(2);
    auto treble = document.parts[0]->staffs[0]->voices[0];
    auto bass = document.parts[0]->staffs[1]->voices[0];
    for (int i = 0; i < 10 * 2; ++i) {
        insertNote(document, treble, {i, 2}, {{1, 2}, NoteValueBase::half, 0}, NoteStep::A, 4);
        insertNote(document, bass, {i, 2}, {{1, 2}, NoteValueBase::half, 0}, NoteStep::D, 3);
    }

    // Three flats in measure 2, inside the first line, one sharp in measure 4, which starts the second line, and C major in measure 6.
    // The first line ends with a courtesy key signature for measure 4.
    document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(1, 1), int16_t(-3)));
    document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(3, 1), int16_t(1)));
    document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(5, 1), int16_t(0)));
    document.notify();

    auto controller = test::makeController(std::move(document), {815, 1000});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "key-changes"));
    expectSameAfterSaving(*controller, "key-changes");
}

TEST(SnapshotTest, TimeSignatures)
{
    auto document = Document::newDocument();
    auto voice = document.parts[0]->staffs[0]->voices[0];

    // 3/4, 2/2, 12/8 and 6/8, with a quarter note at the start of each measure.
    // In 12/8, the count has two digits and the unit is centered under it.
    struct Meter {
        Fraction start;
        int16_t count;
        int16_t unit;
    };
    const Meter Meters[] = {{{0, 1}, 3, 4}, {{3, 4}, 2, 2}, {{7, 4}, 12, 8}, {{13, 4}, 6, 8}};
    for (auto &meter : Meters) {
        document.setTimeSignature(std::make_shared<TimeSignature>(ID::generate(), meter.start, meter.count, meter.unit));
        insertQuarterNote(document, voice, meter.start, NoteStep::B, 4);
    }
    document.notify();

    auto controller = test::makeController(std::move(document), {800, 300});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "time-signatures"));
    expectSameAfterSaving(*controller, "time-signatures");
}

TEST(SnapshotTest, NoteValues)
{
    auto document = Document::newDocument();
    auto voice = document.parts[0]->staffs[0]->voices[0];

    // A breve in a 2/1 measure, then from a whole note to a 128th note.
    // The stems of the 32nd notes and shorter are longer, to meet their flags.
    document.setTimeSignature(std::make_shared<TimeSignature>(ID::generate(), Fraction(0, 1), int16_t(2), int16_t(1)));
    insertNote(document, voice, {0, 1}, {{2, 1}, NoteValueBase::breve, 0}, NoteStep::B, 4);

    const NoteValue Values[] = {
        {{1, 1}, NoteValueBase::whole, 0},
        {{1, 2}, NoteValueBase::half, 0},
        {{1, 4}, NoteValueBase::quarter, 0},
        {{1, 8}, NoteValueBase::eighth, 0},
        {{1, 16}, NoteValueBase::_16th, 0},
        {{1, 32}, NoteValueBase::_32nd, 0},
        {{1, 64}, NoteValueBase::_64th, 0},
        {{1, 128}, NoteValueBase::_128th, 0},
    };
    Fraction time(2, 1);
    for (auto &value : Values) {
        insertNote(document, voice, time, value, NoteStep::B, 4);
        time = time + value.time;
    }
    document.notify();

    auto controller = test::makeController(std::move(document), {1000, 200});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "note-values"));
    expectSameAfterSaving(*controller, "note-values");
}

TEST(SnapshotTest, LineBreaks)
{
    auto document = Document::newDocument();
    auto staff = document.parts[0]->staffs[0];
    auto voice = staff->voices[0];
    document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(0, 1), int16_t(2)));

    // A scale up and down over twelve measures, with a half note tied over the first line break, which comes after measure 3.
    static constexpr NoteStep Steps[] = {NoteStep::D, NoteStep::E, NoteStep::F, NoteStep::G, NoteStep::A, NoteStep::B, NoteStep::C};
    for (int i = 0; i < 6 * 4; ++i) {
        if (i == 12) {
            continue;
        }
        auto step = i % 14 < 7 ? i % 7 : 6 - i % 7;
        auto octave = Steps[step] == NoteStep::C ? 5 : 4;
        if (i == 11) {
            insertNote(document, voice, {11, 4}, {{1, 2}, NoteValueBase::half, 0}, Steps[step], octave);
            continue;
        }
        insertQuarterNote(document, voice, {i, 4}, Steps[step], octave);
    }

    // The bass clef from measure 7, which starts the third line: written before the barline at the end of the second line, and in the header of the third.
    document.setClef(staff, std::make_shared<ClefEvent>(ID::generate(), Fraction(6, 1), ClefSign::F, 2));
    for (int i = 6 * 4; i < 12 * 4; ++i) {
        insertQuarterNote(document, voice, {i, 4}, Steps[i % 7], 3);
    }
    document.notify();

    auto controller = test::makeController(std::move(document), {800, 500});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "line-breaks"));
    expectSameAfterSaving(*controller, "line-breaks");
}

TEST(SnapshotTest, TabStaves)
{
    // A guitar with a five-line staff and a tab staff under it, and a bass with a tab staff alone.
    Document document;
    document.setTimeSignature(std::make_shared<TimeSignature>(ID::generate(), Fraction(0, 1), int16_t(4), int16_t(4)));
    auto guitar = test::addTabPart(document, GuitarTuning, StaffNotation::Both);
    auto bass = test::addTabPart(document, Bass4Tuning, StaffNotation::Tab);
    document.setClef(guitar, std::make_shared<ClefEvent>(ID::generate(), Fraction(0, 1), ClefSign::G, -2));
    document.setClef(bass, std::make_shared<ClefEvent>(ID::generate(), Fraction(0, 1), ClefSign::F, 2));

    const NoteValue Quarter = {{1, 4}, NoteValueBase::quarter, 0};
    const NoteValue Whole = {{1, 1}, NoteValueBase::whole, 0};

    // Frets of one and two digits, on the top and the bottom string, and a note without a tab position, which the tab staff leaves out.
    auto guitarVoice = guitar->voices[0];
    insertTabChord(document, guitarVoice, {0, 4}, Quarter, {{{0, 3, NoteStep::E}, 6, 0}});
    insertTabChord(document, guitarVoice, {1, 4}, Quarter, {{{0, 4, NoteStep::E}, 6, 12}});
    insertTabChord(document, guitarVoice, {2, 4}, Quarter, {{{0, 6, NoteStep::E}, 1, 24}});
    insertNote(document, guitarVoice, {3, 4}, Quarter, NoteStep::C, 5);
    // A chord, with the D on the line between two frets.
    insertTabChord(document, guitarVoice, {1, 1}, Whole, {{{0, 4, NoteStep::C}, 5, 3}, {{0, 4, NoteStep::E}, 4, 2}, {{0, 4, NoteStep::G}, 3, 0}, {{0, 5, NoteStep::C}, 2, 1}, {{0, 5, NoteStep::E}, 1, 0}});

    auto bassVoice = bass->voices[0];
    insertTabChord(document, bassVoice, {0, 4}, Quarter, {{{0, 2, NoteStep::E}, 4, 0}});
    insertTabChord(document, bassVoice, {1, 4}, Quarter, {{{0, 2, NoteStep::B}, 3, 2}});
    insertTabChord(document, bassVoice, {2, 4}, Quarter, {{{0, 3, NoteStep::D}, 2, 0}});
    insertTabChord(document, bassVoice, {3, 4}, Quarter, {{{0, 3, NoteStep::A}, 1, 2}});
    insertTabChord(document, bassVoice, {1, 1}, Whole, {{{0, 2, NoteStep::E}, 4, 0}});

    // Two sharps from measure 5, which starts the second line, so the first line ends with a courtesy key signature that the tab staves leave out.
    for (int measure = 2; measure < 10; ++measure) {
        insertTabChord(document, guitarVoice, {measure, 1}, Whole, {{{0, 4, NoteStep::G}, 3, 0}});
        insertTabChord(document, bassVoice, {measure, 1}, Whole, {{{0, 2, NoteStep::G}, 3, 10}});
    }
    document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(0, 1), int16_t(0)));
    document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(4, 1), int16_t(2)));
    document.notify();

    auto controller = test::makeController(std::move(document), {810, 1100});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "tab-staves"));
    expectSameAfterSaving(*controller, "tab-staves");
}

TEST(SnapshotTest, TabRhythm)
{
    Document document;
    document.setTimeSignature(std::make_shared<TimeSignature>(ID::generate(), Fraction(0, 1), int16_t(4), int16_t(4)));
    auto guitar = test::addTabPart(document, GuitarTuning, StaffNotation::Both);
    auto bass = test::addTabPart(document, Bass4Tuning, StaffNotation::Tab);
    document.setClef(guitar, std::make_shared<ClefEvent>(ID::generate(), Fraction(0, 1), ClefSign::G, -2));
    document.setClef(bass, std::make_shared<ClefEvent>(ID::generate(), Fraction(0, 1), ClefSign::F, 2));

    // Measure 1: a whole note, circled without a stem.
    // Measure 2: a half note with a fret of two digits, a dotted quarter, and an eighth.
    // Measure 3: a 16th and a 32nd, the rests after them, and a half note over the barline, which draws its fret again.
    // Measure 4: the rest of that note, a dotted half chord, and a quarter rest.
    auto voice = guitar->voices[0];
    insertTabChord(document, voice, {0, 1}, {{1, 1}, NoteValueBase::whole, 0}, {{{0, 4, NoteStep::G}, 3, 0}});
    insertTabChord(document, voice, {1, 1}, {{1, 2}, NoteValueBase::half, 0}, {{{0, 4, NoteStep::E}, 6, 12}});
    insertTabChord(document, voice, {6, 4}, {{3, 8}, NoteValueBase::quarter, 1}, {{{0, 4, NoteStep::A}, 3, 2}});
    insertTabChord(document, voice, {15, 8}, {{1, 8}, NoteValueBase::eighth, 0}, {{{0, 4, NoteStep::B}, 2, 0}});
    insertTabChord(document, voice, {2, 1}, {{1, 16}, NoteValueBase::_16th, 0}, {{{0, 5, NoteStep::C}, 2, 1}});
    insertTabChord(document, voice, {33, 16}, {{1, 32}, NoteValueBase::_32nd, 0}, {{{0, 5, NoteStep::D}, 2, 3}});
    insertTabChord(document, voice, {11, 4}, {{1, 2}, NoteValueBase::half, 0}, {{{0, 4, NoteStep::D}, 4, 0}});
    insertTabChord(document, voice, {13, 4}, {{3, 4}, NoteValueBase::half, 1}, {{{0, 4, NoteStep::C}, 5, 3}, {{0, 4, NoteStep::E}, 4, 2}, {{0, 4, NoteStep::G}, 3, 0}});

    // A bass that rests in measure 2, with a dotted half rest in measure 3.
    auto bassVoice = bass->voices[0];
    insertTabChord(document, bassVoice, {0, 1}, {{1, 1}, NoteValueBase::whole, 0}, {{{0, 3, NoteStep::C}, 2, 10}});
    insertTabChord(document, bassVoice, {11, 4}, {{1, 4}, NoteValueBase::quarter, 0}, {{{0, 2, NoteStep::A}, 3, 0}});
    insertTabChord(document, bassVoice, {3, 1}, {{1, 4}, NoteValueBase::quarter, 0}, {{{0, 2, NoteStep::E}, 4, 0}});
    document.setMinimumMeasureCount(4);
    document.notify();

    auto controller = test::makeController(std::move(document), {800, 700});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "tab-rhythm"));
    expectSameAfterSaving(*controller, "tab-rhythm");
}

TEST(SnapshotTest, TabBeams)
{
    Document document;
    document.setTimeSignature(std::make_shared<TimeSignature>(ID::generate(), Fraction(0, 1), int16_t(4), int16_t(4)));
    auto guitar = test::addTabPart(document, GuitarTuning, StaffNotation::Both);
    document.setClef(guitar, std::make_shared<ClefEvent>(ID::generate(), Fraction(0, 1), ClefSign::G, -2));
    const NoteValue Eighth = {{1, 8}, NoteValueBase::eighth, 0};
    const NoteValue Sixteenth = {{1, 16}, NoteValueBase::_16th, 0};
    auto voice1 = guitar->voices[0];
    auto voice2 = guitar->voices[1];

    // Measure 1: eighths on the low strings, and on the high strings with a chord.
    insertTabChord(document, voice1, {0, 8}, Eighth, {{{0, 3, NoteStep::E}, 6, 0}});
    insertTabChord(document, voice1, {1, 8}, Eighth, {{{0, 3, NoteStep::G}, 6, 3}});
    insertTabChord(document, voice1, {2, 8}, Eighth, {{{0, 3, NoteStep::A}, 5, 0}});
    insertTabChord(document, voice1, {3, 8}, Eighth, {{{0, 4, NoteStep::C}, 5, 3}});
    insertTabChord(document, voice1, {4, 8}, Eighth, {{{0, 5, NoteStep::E}, 1, 0}});
    insertTabChord(document, voice1, {5, 8}, Eighth, {{{0, 5, NoteStep::C}, 2, 1}, {{0, 5, NoteStep::E}, 1, 0}});
    insertTabChord(document, voice1, {6, 8}, Eighth, {{{0, 4, NoteStep::B}, 2, 0}});
    insertTabChord(document, voice1, {7, 8}, Eighth, {{{0, 4, NoteStep::G}, 3, 0}});

    // Measure 2: the C3 is under the lowest string, so the tab staff leaves it out and breaks the beam there.
    insertTabChord(document, voice1, {8, 8}, Eighth, {{{0, 3, NoteStep::E}, 6, 0}});
    insertTabChord(document, voice1, {9, 8}, Eighth, {{{0, 3, NoteStep::F}, 6, 1}});
    insertNote(document, voice1, {10, 8}, Eighth, NoteStep::C, 3);
    insertTabChord(document, voice1, {11, 8}, Eighth, {{{0, 3, NoteStep::G}, 6, 3}});
    for (int i = 0; i < 8; ++i) {
        insertTabChord(document, voice1, Fraction(3, 2) + Fraction(i, 16), Sixteenth, {{{0, 4, NoteStep::A}, 3, 2}});
    }

    // Measure 3: two voices, with their beams on either side.
    for (int i = 0; i < 8; ++i) {
        insertTabChord(document, voice1, Fraction(2, 1) + Fraction(i, 8), Eighth, {{{0, 5, NoteStep::E}, 1, 0}});
        insertTabChord(document, voice2, Fraction(2, 1) + Fraction(i, 8), Eighth, {{{0, 5, NoteStep::C}, 2, 1}});
    }
    document.notify();

    auto controller = test::makeController(std::move(document), {1200, 500});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "tab-beams"));
    expectSameAfterSaving(*controller, "tab-beams");
}

TEST(SnapshotTest, TupletsWithBeams)
{
    Document document;
    document.setTimeSignature(std::make_shared<TimeSignature>(ID::generate(), Fraction(0, 1), int16_t(4), int16_t(4)));
    auto guitar = test::addTabPart(document, GuitarTuning, StaffNotation::Both);
    document.setClef(guitar, std::make_shared<ClefEvent>(ID::generate(), Fraction(0, 1), ClefSign::G, -2));
    auto voice = guitar->voices[0];
    const NoteValue EighthOfTriplet = {{1, 12}, NoteValueBase::eighth, 0};
    const NoteValue SixteenthOfTriplet = {{1, 24}, NoteValueBase::_16th, 0};
    auto tuplet = [&](Fraction time, Fraction duration, int actual, int normal) {
        document.addTuplet(voice, std::make_shared<TupletGroup>(ID::generate(), time, duration, actual, normal));
    };

    // Triplets with their own beams, stems up and down, on the low and the high strings.
    tuplet({0, 1}, {1, 4}, 3, 2);
    insertTabChord(document, voice, {0, 12}, EighthOfTriplet, {{{0, 3, NoteStep::A}, 5, 0}});
    insertTabChord(document, voice, {1, 12}, EighthOfTriplet, {{{0, 4, NoteStep::C}, 5, 3}});
    insertTabChord(document, voice, {2, 12}, EighthOfTriplet, {{{0, 4, NoteStep::E}, 4, 2}});
    tuplet({1, 4}, {1, 4}, 3, 2);
    insertTabChord(document, voice, {3, 12}, EighthOfTriplet, {{{0, 5, NoteStep::A}, 1, 5}});
    insertTabChord(document, voice, {4, 12}, EighthOfTriplet, {{{0, 5, NoteStep::G}, 1, 3}});
    insertTabChord(document, voice, {5, 12}, EighthOfTriplet, {{{0, 5, NoteStep::E}, 1, 0}});
    // A triplet of 16ths that shares the beam of its beat keeps its bracket.
    insertTabChord(document, voice, {4, 8}, {{1, 8}, NoteValueBase::eighth, 0}, {{{0, 4, NoteStep::G}, 3, 0}});
    tuplet({5, 8}, {1, 8}, 3, 2);
    insertTabChord(document, voice, {15, 24}, SixteenthOfTriplet, {{{0, 4, NoteStep::A}, 3, 2}});
    insertTabChord(document, voice, {16, 24}, SixteenthOfTriplet, {{{0, 4, NoteStep::B}, 2, 0}});
    insertTabChord(document, voice, {17, 24}, SixteenthOfTriplet, {{{0, 5, NoteStep::C}, 2, 1}});
    // The tab staff leaves out the first note, which no string plays, so it has a bracket there.
    tuplet({3, 4}, {1, 4}, 3, 2);
    insertNote(document, voice, {9, 12}, EighthOfTriplet, NoteStep::C, 3);
    insertTabChord(document, voice, {10, 12}, EighthOfTriplet, {{{0, 3, NoteStep::E}, 6, 0}});
    insertTabChord(document, voice, {11, 12}, EighthOfTriplet, {{{0, 3, NoteStep::G}, 6, 3}});
    document.notify();

    auto controller = test::makeController(std::move(document), {1000, 400});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "tuplets-with-beams"));
    expectSameAfterSaving(*controller, "tuplets-with-beams");
}

TEST(SnapshotTest, CursorOnATabRow)
{
    Document document;
    document.setTimeSignature(std::make_shared<TimeSignature>(ID::generate(), Fraction(0, 1), int16_t(4), int16_t(4)));
    auto guitar = test::addTabPart(document, GuitarTuning, StaffNotation::Both);
    document.setClef(guitar, std::make_shared<ClefEvent>(ID::generate(), Fraction(0, 1), ClefSign::G, -2));
    insertTabChord(document, guitar->voices[0], {0, 1}, {{1, 4}, NoteValueBase::quarter, 0}, {{{0, 4, NoteStep::G}, 3, 0}});
    document.notify();

    auto controller = test::makeController(std::move(document), {800, 300});
    auto &editor = *controller->editor;
    editor.cursor.time = {1, 4};
    editor.moveCursorToRow(1);
    editor.moveCursorToString(2);
    EXPECT_TRUE(test::matchesSnapshot(*controller, "cursor-on-a-tab-row"));
}

// The cursor at the start of measure 3, after a chord in measure 2 that Shift with Up or Down would move, so the string is drawn in both measures.
TEST(SnapshotTest, CursorAtTheStartOfAMeasureOnATabRow)
{
    Document document;
    document.setTimeSignature(std::make_shared<TimeSignature>(ID::generate(), Fraction(0, 1), int16_t(4), int16_t(4)));
    auto guitar = test::addTabPart(document, GuitarTuning, StaffNotation::Tab);
    const NoteValue Half = {{1, 2}, NoteValueBase::half, 0};
    insertTabChord(document, guitar->voices[0], {0, 1}, Half, {{{0, 4, NoteStep::G}, 3, 0}});
    insertTabChord(document, guitar->voices[0], {3, 2}, Half, {{{0, 4, NoteStep::A}, 3, 2}});
    insertTabChord(document, guitar->voices[0], {2, 1}, Half, {{{0, 4, NoteStep::B}, 3, 4}});
    document.notify();

    auto controller = test::makeController(std::move(document), {800, 300});
    auto &editor = *controller->editor;
    editor.cursor.time = {2, 1};
    editor.moveCursorToString(2);
    EXPECT_TRUE(test::matchesSnapshot(*controller, "cursor-at-the-start-of-a-measure-on-a-tab-row"));
}

TEST(SnapshotTest, StringsForNoteKeys)
{
    Document document;
    document.setTimeSignature(std::make_shared<TimeSignature>(ID::generate(), Fraction(0, 1), int16_t(4), int16_t(4)));
    auto guitar = test::addTabPart(document, GuitarTuning, StaffNotation::Both);
    document.setClef(guitar, std::make_shared<ClefEvent>(ID::generate(), Fraction(0, 1), ClefSign::G, -2));
    document.notify();
    auto controller = test::makeController(std::move(document), {800, 300});

    // A scale from C4, then a C major chord and an A minor chord.
    type(*controller, Key::Num8);
    for (auto key : {test::NoteC, test::NoteD, test::NoteE, test::NoteF, test::NoteG, test::NoteA, test::NoteB}) {
        type(*controller, key);
    }
    type(*controller, Key::Greater, KeyModifier::Shift);
    type(*controller, test::NoteC);
    type(*controller, Key::Num2);
    type(*controller, Key::H, KeyModifier::Shift);
    type(*controller, Key::Less, KeyModifier::Shift);
    for (auto key : {test::NoteC, test::NoteE, test::NoteG}) {
        type(*controller, key);
    }
    type(*controller, Key::Greater, KeyModifier::Shift);
    for (test::Press key : std::initializer_list<test::Press>{test::NoteC, test::NoteE, Key::Enter}) {
        type(*controller, key);
    }
    type(*controller, Key::Less, KeyModifier::Shift);
    type(*controller, Key::Less, KeyModifier::Shift);
    type(*controller, test::NoteA);
    type(*controller, Key::Greater, KeyModifier::Shift);
    for (auto key : {test::NoteE, test::NoteA}) {
        type(*controller, key);
    }
    type(*controller, Key::Greater, KeyModifier::Shift);
    for (test::Press key : std::initializer_list<test::Press>{test::NoteC, test::NoteE, Key::Enter}) {
        type(*controller, key);
    }

    EXPECT_TRUE(test::matchesSnapshot(*controller, "strings-for-note-names"));
    expectSameDocumentAfterSaving(*controller);
}

class MNXSnapshotTest : public testing::TestWithParam<std::string> {};

TEST_P(MNXSnapshotTest, Renders)
{
    auto path = std::string(KEYSCORE_MNX_EXAMPLES_DIR) + "/" + GetParam() + ".json";
    auto document = test::load(path);
    ASSERT_TRUE(document) << document.error();

    auto controller = test::makeController(std::move(document.value()), {800, 200});
    EXPECT_TRUE(test::matchesSnapshot(*controller, QString::fromStdString("mnx-" + GetParam())));
}

// The snapshots record the current output, including known bugs.
// Update them when a fix changes the output.
INSTANTIATE_TEST_SUITE_P(W3C, MNXSnapshotTest,
                         testing::Values("hello-world", "two-bar-c-major-scale", "dotted-notes", "accidentals", "three-note-chord-and-half-rest", "multiple-voices", "tuplets"),
                         [](const testing::TestParamInfo<std::string> &info) {
                             auto name = info.param;
                             for (auto &c : name) {
                                 if (c == '-') {
                                     c = '_';
                                 }
                             }
                             return name;
                         });

TEST(SnapshotTest, StartOfASystem)
{
    // Two voices over a piano and a guitar: a brace, a bracket, and barlines through the rows of each part.
    // The voices have the same name, so they are numbered. The guitar has no short name.
    auto document = Document::newDocument();
    document.setPartName(document.parts[0], "Vocals", "Vo.");
    auto melody = document.parts[0]->staffs[0];

    auto harmony = std::make_shared<Part>();
    harmony->id = ID::generate();
    document.addPart(harmony);
    document.setPartName(harmony, "Vocals", "Vo.");
    auto harmonyStaff = std::make_shared<Staff>();
    harmonyStaff->id = ID::generate();
    document.addStaff(harmony, harmonyStaff);

    auto piano = std::make_shared<Part>();
    piano->id = ID::generate();
    document.addPart(piano);
    document.setPartName(piano, "Piano", "Pno.");
    for (auto [sign, staffPosition] : {std::pair(ClefSign::G, -2), std::pair(ClefSign::F, 2)}) {
        auto staff = std::make_shared<Staff>();
        staff->id = ID::generate();
        document.addStaff(piano, staff);
        document.setClef(staff, std::make_shared<ClefEvent>(ID::generate(), Fraction::zero(), sign, staffPosition));
    }

    auto guitar = test::addTabPart(document, GuitarTuning, StaffNotation::Both);
    document.setClef(guitar, std::make_shared<ClefEvent>(ID::generate(), Fraction::zero(), ClefSign::G, -2));
    document.setPartName(document.parts.back(), "Guitar", "");

    for (int i = 0; i < 6 * 4; ++i) {
        insertQuarterNote(document, melody->voices[0], {i, 4}, NoteStep::A, 4);
    }
    document.setBarline(std::make_shared<Barline>(ID::generate(), Fraction(2, 1), BarlineType::_double));
    document.setBarline(std::make_shared<Barline>(ID::generate(), Fraction(5, 1), BarlineType::final));
    document.notify();

    auto controller = test::makeController(std::move(document), {900, 1300});
    EXPECT_TRUE(test::matchesSnapshot(*controller, "start-of-a-system"));
    expectSameAfterSaving(*controller, "start-of-a-system");
}
