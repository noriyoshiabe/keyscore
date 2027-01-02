#include "TestSupport.h"

#include "core/Action.h"
#include "core/Controller.h"
#include "core/Document.h"
#include "core/Event.h"
#include "core/Layout.h"
#include "core/LayoutInflater.h"
#include "core/PitchSpelling.h"
#include "core/Responder.h"
#include "core/Tuning.h"
#include "core/Type.h"
#include "core/View.h"
#include "core/Window.h"

#include <QTemporaryDir>
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace test;

std::shared_ptr<Controller> makeController()
{
    return test::makeController(Document::newDocument(), {800, 200});
}

void send(Controller &controller, KeyEventType type, Press key, bool repeat = false, KeyModifier modifier = KeyModifier::None)
{
    controller.window->dispatchKeyEvent(key.event(type, modifier, repeat));
}

void type(Controller &controller, Press key)
{
    send(controller, KeyEventType::Down, key);
    send(controller, KeyEventType::Up, key);
}

void type(Controller &controller, Press key, KeyModifier modifier)
{
    send(controller, KeyEventType::Down, key, false, modifier);
    send(controller, KeyEventType::Up, key, false, modifier);
}

void type(Controller &controller, std::initializer_list<Press> keys)
{
    for (auto key : keys) {
        type(controller, key);
    }
}

void down(Controller &controller, Press key, KeyModifier modifier = KeyModifier::None)
{
    send(controller, KeyEventType::Down, key, false, modifier);
}

void up(Controller &controller, Press key, KeyModifier modifier = KeyModifier::None)
{
    send(controller, KeyEventType::Up, key, false, modifier);
}

void typeField(Controller &controller, Key opener, std::initializer_list<Press> keys)
{
    type(controller, opener, KeyModifier::Shift);
    type(controller, keys);
    type(controller, Key::Enter);
}

std::vector<Pitch> chordPitches(const VoiceEvent &event)
{
    std::vector<Pitch> pitches;
    for (auto &note : event.as<NoteEvent>().notes) {
        pitches.push_back(note->pitch);
    }
    return pitches;
}

const Voice &cursorVoice(Controller &controller)
{
    return *controller.editor->cursorVoice();
}

// The staff of the new document, a guitar with both rows, and a bass with a tab row alone.
std::shared_ptr<Controller> makeTabController(int fifths = 0)
{
    auto document = Document::newDocument();
    document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(0, 1), int16_t(fifths)));
    auto guitar = test::addTabPart(document, GuitarTuning, StaffNotation::Both);
    auto bass = test::addTabPart(document, Bass4Tuning, StaffNotation::Tab);
    document.setClef(guitar, std::make_shared<ClefEvent>(ID::generate(), Fraction(0, 1), ClefSign::G, -2));
    document.setClef(bass, std::make_shared<ClefEvent>(ID::generate(), Fraction(0, 1), ClefSign::F, 2));
    document.notify();
    return test::makeController(std::move(document), {800, 600});
}

// The cursor on the tab row of the guitar.
std::shared_ptr<Controller> makeGuitarController(int fifths = 0)
{
    auto controller = makeTabController(fifths);
    type(*controller, Key::Down, KeyModifier::Alt);
    type(*controller, Key::Down, KeyModifier::Alt);
    return controller;
}

std::vector<TabPosition> chordTabs(const VoiceEvent &event)
{
    std::vector<TabPosition> tabs;
    for (auto &note : event.as<NoteEvent>().notes) {
        tabs.push_back(note->tab.value_or(TabPosition{0, 0}));
    }
    return tabs;
}

std::vector<TabPosition> voiceTabs(Controller &controller)
{
    std::vector<TabPosition> tabs;
    for (auto &[time, event] : controller.editor->cursorVoice()->events) {
        auto chord = chordTabs(*event);
        tabs.insert(tabs.end(), chord.begin(), chord.end());
    }
    return tabs;
}

std::vector<Fraction> eventTimes(Controller &controller)
{
    std::vector<Fraction> times;
    for (auto &[time, event] : cursorVoice(controller).events) {
        times.push_back(time);
    }
    return times;
}

}

TEST(ControllerTest, RepeatedNoteKeyInsertsOneNote)
{
    auto controller = makeController();

    send(*controller, KeyEventType::Down, NoteC);
    send(*controller, KeyEventType::Down, NoteC, true);
    send(*controller, KeyEventType::Down, NoteC, true);
    send(*controller, KeyEventType::Up, NoteC);

    EXPECT_EQ(cursorVoice(*controller).events.size(), 1u);
}

TEST(ControllerTest, RepeatedKeyUpKeepsTheChordOpen)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});

    down(*controller, NoteC);
    send(*controller, KeyEventType::Up, NoteC, true);
    send(*controller, KeyEventType::Down, NoteC, true);
    down(*controller, NoteE);

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(chordPitches(*events.begin()->second).size(), 2u);

    up(*controller, NoteC);
    up(*controller, NoteE);

    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));
}

TEST(ControllerTest, KeyUpOfAKeyNotPressedIsIgnored)
{
    auto controller = makeController();

    down(*controller, NoteC);
    up(*controller, NoteE);

    EXPECT_EQ(controller->editor->cursor.time, Fraction(0, 1));
}

TEST(ControllerTest, NoteKeyConfirmsTheTypedNoteValue)
{
    auto controller = makeController();

    type(*controller, {Key::Num1, Key::Num6, NoteC});

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events.begin()->second->duration, Fraction(1, 16));
}

TEST(ControllerTest, EnterConfirmsTheNoteValueWithoutANote)
{
    auto controller = makeController();

    type(*controller, {Key::Num4, Key::Period, Key::Enter});

    EXPECT_EQ(controller->editor->selectedNoteValue.time, Fraction(3, 8));
    EXPECT_TRUE(cursorVoice(*controller).events.empty());
    EXPECT_EQ(controller->statusText(), "Note value: dotted quarter    Octave: 4    Voice: 1");
}

TEST(ControllerTest, OldNoteValueStaysUntilTheNewOneIsConfirmed)
{
    auto controller = makeController();
    type(*controller, {Key::Num8, Key::Enter});

    type(*controller, {Key::Num1, Key::Num6});

    EXPECT_EQ(controller->editor->selectedNoteValue.time, Fraction(1, 8));
    EXPECT_EQ(controller->statusText(), "Note value: eighth    Typing: 16    Octave: 4    Voice: 1");
}

TEST(ControllerTest, InvalidNoteValueKeepsTheKeysAndIgnoresTheNote)
{
    auto controller = makeController();

    type(*controller, {Key::Num3, NoteC});

    EXPECT_TRUE(cursorVoice(*controller).events.empty());
    EXPECT_EQ(controller->statusText(), "Note value: whole    Typing: 3 (3 is not a note value)    Octave: 4    Voice: 1");

    type(*controller, {Key::Backspace, Key::Num2, NoteC});

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events.begin()->second->duration, Fraction(1, 2));
}

TEST(ControllerTest, EscapeKeepsTheOldNoteValue)
{
    auto controller = makeController();
    type(*controller, {Key::Num8, Key::Enter});

    type(*controller, {Key::Num1, Key::Num6, Key::Escape, NoteC});

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events.begin()->second->duration, Fraction(1, 8));
}

TEST(ControllerTest, BackspaceOverTheLastKeyEndsTheTyping)
{
    auto controller = makeController();

    type(*controller, {Key::Num8, Key::Backspace});

    EXPECT_EQ(controller->statusText(), "Note value: whole    Octave: 4    Voice: 1");
}

TEST(ControllerTest, NoteKeyWithShiftJoinsAnOpenChord)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});

    // Shift is still down from `>` when the next note key goes down.
    down(*controller, NoteC);
    type(*controller, Key::Greater, KeyModifier::Shift);
    down(*controller, NoteE, KeyModifier::Shift);
    up(*controller, NoteC);
    up(*controller, NoteE);

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(chordPitches(*events.begin()->second), (std::vector{Pitch{0, 4, NoteStep::C}, Pitch{0, 5, NoteStep::E}}));

    // Without an open chord, Shift with a note key is not a note.
    type(*controller, NoteD, KeyModifier::Shift);
    EXPECT_EQ(events.size(), 1u);
}

TEST(ControllerTest, NoteKeysPlayTheKeysOfAPianoFromTheOctaveOfTheStaff)
{
    auto controller = makeController();
    type(*controller, {Key::Num1, Key::Num6, Key::Enter});

    for (auto place : {KeyPlace::A, KeyPlace::W, KeyPlace::S, KeyPlace::E, KeyPlace::D, KeyPlace::F, KeyPlace::T, KeyPlace::G, KeyPlace::Y,
                       KeyPlace::H, KeyPlace::U, KeyPlace::J, KeyPlace::K, KeyPlace::O, KeyPlace::L, KeyPlace::P, KeyPlace::Semicolon, KeyPlace::Quote}) {
        type(*controller, place);
    }

    std::vector<int> played;
    for (auto &[time, event] : cursorVoice(*controller).events) {
        played.push_back(semitones(chordPitches(*event)[0]));
    }
    auto c4 = semitones({0, 4, NoteStep::C});
    ASSERT_EQ(played.size(), 18u);
    for (int i = 0; i < 18; ++i) {
        EXPECT_EQ(played[i], c4 + i);
    }
}

TEST(ControllerTest, NoteKeysAreSpelledByTheKeyAndTheMeasure)
{
    auto controller = makeController();
    typeField(*controller, Key::K, {Key::F});
    type(*controller, {Key::Num4, Key::Enter});

    // B flat of the key, a B natural, then the B flat again with an accidental, and D flat.
    type(*controller, {KeyPlace::U, KeyPlace::J, KeyPlace::U, KeyPlace::W});

    std::vector<Pitch> pitches;
    for (auto &[time, event] : cursorVoice(*controller).events) {
        pitches.push_back(chordPitches(*event)[0]);
    }
    EXPECT_EQ(pitches, (std::vector{Pitch{-1, 4, NoteStep::B}, Pitch{0, 4, NoteStep::B}, Pitch{-1, 4, NoteStep::B}, Pitch{-1, 4, NoteStep::D}}));
}

TEST(ControllerTest, ModifiersTurnANoteKeyIntoACommand)
{
    auto controller = makeController();
    auto press = Press(Key::S);
    press.place = KeyPlace::S;

    type(*controller, press, KeyModifier::Shift);
    EXPECT_TRUE(controller->editor->slur);
    type(*controller, press, KeyModifier::Control);
    type(*controller, press, KeyModifier::Alt);
    EXPECT_TRUE(cursorVoice(*controller).events.empty());

    type(*controller, press);
    EXPECT_EQ(chordPitches(*cursorVoice(*controller).events.begin()->second), (std::vector{Pitch{0, 4, NoteStep::D}}));
}

TEST(ControllerTest, LettersAwayFromTheNoteKeysEnterNoNotes)
{
    auto controller = makeController();

    // The label of a key does not make it a note.
    type(*controller, {Key::C, Key::B, Key::A, Key::R});

    EXPECT_TRUE(cursorVoice(*controller).events.empty());
}

TEST(ControllerTest, SpellingKeysRespellTheChordBeforeTheCursor)
{
    auto controller = makeController();
    type(*controller, KeyPlace::W);
    auto &event = *cursorVoice(*controller).events.begin()->second;
    auto cSharp = Pitch{1, 4, NoteStep::C};
    auto dFlat = Pitch{-1, 4, NoteStep::D};

    type(*controller, Key::Minus);
    EXPECT_EQ(chordPitches(event), std::vector{dFlat});
    type(*controller, Key::AsciiCircum);
    EXPECT_EQ(chordPitches(event), std::vector{cSharp});
    type(*controller, Key::Equal);
    EXPECT_EQ(chordPitches(event), (std::vector{Pitch{2, 3, NoteStep::B}}));
    type(*controller, Key::Num0);
    EXPECT_EQ(chordPitches(event), std::vector{cSharp});

    // The changes are one undo step, and the note is another.
    type(*controller, Key::Minus);
    type(*controller, Key::Z, KeyModifier::Control);
    EXPECT_EQ(chordPitches(event), std::vector{cSharp});
    type(*controller, Key::Z, KeyModifier::Control);
    EXPECT_TRUE(cursorVoice(*controller).events.empty());
}

TEST(ControllerTest, SpellingAfterAPitchMoveIsAnotherUndoStep)
{
    auto controller = makeController();
    type(*controller, {NoteC, Key::Up, Key::Minus});
    auto &event = *cursorVoice(*controller).events.begin()->second;
    ASSERT_EQ(chordPitches(event), (std::vector{Pitch{-1, 4, NoteStep::D}}));

    type(*controller, Key::Z, KeyModifier::Control);
    EXPECT_EQ(chordPitches(event), (std::vector{Pitch{1, 4, NoteStep::C}}));
}

TEST(ControllerTest, SpellingKeysRespellTheNotesTiedToTheChord)
{
    auto controller = makeController();
    // A C sharp on each side of the start of a triplet, tied, after a C sharp that is not.
    type(*controller, {Key::Num4, KeyPlace::W, Key::Space, KeyPlace::W, Key::Num8, Key::Slash, Key::Num3, Key::Tab});
    auto pitches = [&] {
        std::vector<Pitch> pitches;
        for (auto &[time, event] : cursorVoice(*controller).events) {
            pitches.push_back(chordPitches(*event)[0]);
        }
        return pitches;
    };
    auto cSharp = Pitch{1, 4, NoteStep::C};
    auto dFlat = Pitch{-1, 4, NoteStep::D};
    ASSERT_EQ(pitches(), (std::vector{cSharp, cSharp, cSharp}));

    // From the end of the tie.
    type(*controller, Key::Minus);
    EXPECT_EQ(pitches(), (std::vector{cSharp, dFlat, dFlat}));
    type(*controller, Key::Num0);
    EXPECT_EQ(pitches(), (std::vector{cSharp, cSharp, cSharp}));

    // From its start.
    type(*controller, {Key::Left, Key::Minus});
    EXPECT_EQ(pitches(), (std::vector{cSharp, dFlat, dFlat}));

    // Both ends are one undo step.
    type(*controller, Key::Z, KeyModifier::Control);
    EXPECT_EQ(pitches(), (std::vector{cSharp, cSharp, cSharp}));
}

TEST(ControllerTest, SpellingThatChangesNothingIsNoUndoStep)
{
    auto controller = makeController();
    type(*controller, {NoteC, Key::Num0});

    type(*controller, Key::Z, KeyModifier::Control);

    EXPECT_TRUE(cursorVoice(*controller).events.empty());
}

TEST(ControllerTest, SpellingKeysInAChordChangeThePressedNotes)
{
    auto controller = makeController();

    down(*controller, KeyPlace::W);
    down(*controller, KeyPlace::T);
    up(*controller, KeyPlace::W);
    type(*controller, Key::Minus);
    // The key plays the pitch that the chord has already.
    down(*controller, KeyPlace::W);
    up(*controller, KeyPlace::W);
    up(*controller, KeyPlace::T);

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(chordPitches(*events.begin()->second), (std::vector{Pitch{1, 4, NoteStep::C}, Pitch{-1, 4, NoteStep::G}}));
}

TEST(ControllerTest, SpellingKeysOnATabRowKeepTheFret)
{
    auto controller = makeGuitarController();
    // The G string, and a waiting digit that `-` confirms first.
    type(*controller, {Key::Down, Key::Down, Key::Num1, Key::Minus});

    EXPECT_EQ(chordPitches(*cursorVoice(*controller).events.begin()->second), (std::vector{Pitch{-1, 4, NoteStep::A}}));
    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{3, 1}}));

    // `0` is a fret.
    type(*controller, Key::Num0);
    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{3, 1}, {3, 0}}));
}

TEST(ControllerTest, HeldNoteKeysEnterAChord)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});

    down(*controller, NoteC);
    down(*controller, NoteE);
    down(*controller, NoteG);
    up(*controller, NoteC);
    up(*controller, NoteE);

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(chordPitches(*events.begin()->second).size(), 3u);
    EXPECT_EQ(controller->editor->cursor.time, Fraction(0, 1));

    up(*controller, NoteG);

    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));

    type(*controller, NoteD);

    EXPECT_EQ(events.size(), 2u);
}

TEST(ControllerTest, ChordIsOneUndoStep)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});

    down(*controller, NoteC);
    down(*controller, NoteE);
    up(*controller, NoteE);
    up(*controller, NoteC);
    type(*controller, NoteD);
    type(*controller, Key::Z, KeyModifier::Control);

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(chordPitches(*events.begin()->second).size(), 2u);

    type(*controller, Key::Z, KeyModifier::Control);

    EXPECT_TRUE(events.empty());
    EXPECT_EQ(controller->editor->cursor.time, Fraction(0, 1));

    type(*controller, Key::Z, KeyModifier::Control | KeyModifier::Shift);

    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(chordPitches(*events.begin()->second).size(), 2u);
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));
}

TEST(ControllerTest, GreaterInAnOpenChordMovesOnlyTheOctave)
{
    auto controller = makeController();

    // A chord that spans octaves: C4, G4 and C5.
    down(*controller, NoteC);
    down(*controller, NoteG);
    up(*controller, NoteC);
    type(*controller, Key::Greater, KeyModifier::Shift);
    down(*controller, NoteC);
    up(*controller, NoteG);
    up(*controller, NoteC);

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    std::vector<int> octaves;
    for (auto &pitch : chordPitches(*events.begin()->second)) {
        octaves.push_back(pitch.octave);
    }
    EXPECT_EQ(octaves, (std::vector{4, 4, 5}));
    EXPECT_EQ(controller->editor->octave(), 5);
}

TEST(ControllerTest, GreaterMovesOnlyTheOctaveForTheNextNotes)
{
    auto controller = makeController();

    type(*controller, {NoteC});
    type(*controller, Key::Greater, KeyModifier::Shift);
    type(*controller, {NoteC});

    std::vector<int> octaves;
    for (auto &[time, event] : cursorVoice(*controller).events) {
        octaves.push_back(event->as<NoteEvent>().notes[0]->pitch.octave);
    }
    EXPECT_EQ(octaves, (std::vector{4, 5}));
}

TEST(ControllerTest, CtrlUpMovesTheChordBeforeTheCursorByAnOctave)
{
    auto controller = makeController();

    down(*controller, NoteC);
    down(*controller, NoteE);
    up(*controller, NoteC);
    up(*controller, NoteE);
    type(*controller, Key::Up, KeyModifier::Control);
    type(*controller, Key::Up, KeyModifier::Control);

    for (auto &pitch : chordPitches(*cursorVoice(*controller).events.begin()->second)) {
        EXPECT_EQ(pitch.octave, 6);
    }
    EXPECT_EQ(controller->editor->octave(), 4);

    type(*controller, Key::Z, KeyModifier::Control);

    for (auto &pitch : chordPitches(*cursorVoice(*controller).events.begin()->second)) {
        EXPECT_EQ(pitch.octave, 4);
    }
}

TEST(ControllerTest, UpInAnOpenChordMovesThePressedNotes)
{
    auto controller = makeController();

    down(*controller, NoteC);
    down(*controller, NoteE);
    up(*controller, NoteC);
    type(*controller, Key::Up);
    down(*controller, NoteG);
    up(*controller, NoteE);
    up(*controller, NoteG);

    auto pitches = chordPitches(*cursorVoice(*controller).events.begin()->second);
    ASSERT_EQ(pitches.size(), 3u);
    EXPECT_EQ(pitches[0].step, NoteStep::C);
    EXPECT_EQ(pitches[1].step, NoteStep::F);
    EXPECT_EQ(pitches[2].step, NoteStep::G);

    controller->editor->undo();

    EXPECT_TRUE(cursorVoice(*controller).events.empty());
}

TEST(ControllerTest, NoteValueKeysAreIgnoredInAChord)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});

    down(*controller, NoteC);
    type(*controller, Key::Num8);
    up(*controller, NoteC);

    EXPECT_EQ(cursorVoice(*controller).events.begin()->second->duration, Fraction(1, 4));
    EXPECT_EQ(controller->statusText(), "Note value: quarter    Octave: 4    Voice: 1");
}

TEST(ControllerTest, FocusLossFinishesTheChord)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});

    down(*controller, NoteC);
    down(*controller, NoteE);
    controller->releaseAllKeys();

    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));
    type(*controller, NoteG);
    EXPECT_EQ(cursorVoice(*controller).events.size(), 2u);
}

TEST(ControllerTest, SpaceInsertsARestAsEmptyTime)
{
    auto controller = makeController();

    type(*controller, {Key::Num8, Key::Space, NoteC});

    EXPECT_EQ(eventTimes(*controller), (std::vector<Fraction>{{1, 8}}));
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));

    // Before a note, it moves the note back, and undo moves it forward again.
    type(*controller, {Key::Left, Key::Left, Key::Space});
    EXPECT_EQ(eventTimes(*controller), (std::vector<Fraction>{{1, 4}}));
    type(*controller, Key::Z, KeyModifier::Control);
    EXPECT_EQ(eventTimes(*controller), (std::vector<Fraction>{{1, 8}}));
}

TEST(ControllerTest, SpacePastTheEndAddsMeasures)
{
    auto controller = makeController();
    type(*controller, {Key::Num1, Key::Space, Key::Space});

    EXPECT_EQ(controller->document->measureCount(), 2);
    EXPECT_EQ(controller->editor->cursor.time, Fraction(2, 1));

    type(*controller, Key::Z, KeyModifier::Control);

    EXPECT_EQ(controller->document->measureCount(), 1);
}

TEST(ControllerTest, SpaceWithATupletValueStartsAnEmptyTuplet)
{
    auto controller = makeController();
    type(*controller, {Key::Num8, Key::Slash, Key::Num3, Key::Space, NoteC, NoteD});

    auto &voice = cursorVoice(*controller);
    ASSERT_EQ(voice.tuplets.size(), 1u);
    EXPECT_EQ(voice.tuplets.begin()->second->duration, Fraction(1, 4));
    EXPECT_EQ(eventTimes(*controller), (std::vector<Fraction>{{1, 12}, {1, 6}}));
}

TEST(ControllerTest, NoteWithoutTheRatioOfTheTupletIsRefused)
{
    auto controller = makeController();
    type(*controller, {Key::Num8, Key::Slash, Key::Num3, Key::Space, Key::Num4, Key::Enter, NoteC});

    EXPECT_TRUE(cursorVoice(*controller).events.empty());
    EXPECT_EQ(controller->statusText(), "Note value: quarter    Octave: 4    Voice: 1    The tuplet here is 3:2, so type a note value with / 3");

    type(*controller, Key::Escape);
    EXPECT_EQ(controller->statusText(), "Note value: quarter    Octave: 4    Voice: 1");
}

TEST(ControllerTest, NoteInAFullPartOfATupletIsRefused)
{
    auto controller = makeController();
    type(*controller, {Key::Num8, Key::Slash, Key::Num3, Key::Enter, NoteC, NoteD, NoteE, Key::Left, NoteF});

    EXPECT_EQ(cursorVoice(*controller).events.size(), 3u);
    EXPECT_EQ(controller->editor->notice, "The tuplet has no empty part here");
}

TEST(ControllerTest, RestLongerThanTheEmptyPartOfATupletIsRefused)
{
    auto controller = makeController();
    type(*controller, {Key::Num8, Key::Slash, Key::Num3, Key::Enter, NoteC, Key::Num2, Key::Slash, Key::Num3, Key::Space});

    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 12));
    EXPECT_EQ(controller->editor->notice, "The note value is longer than the empty part of the tuplet");
}

TEST(ControllerTest, BackspaceTakesOutATupletWithOnlyRests)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter, NoteC, Key::Num8, Key::Slash, Key::Num3, Key::Space});
    type(*controller, {Key::Num4, Key::Enter, Key::Right, Key::Right, NoteD});
    auto &voice = cursorVoice(*controller);
    ASSERT_EQ(voice.tuplets.size(), 1u);
    ASSERT_EQ(eventTimes(*controller), (std::vector<Fraction>{{0, 1}, {1, 2}}));

    // From the end of the triplet, back over its rests.
    type(*controller, {Key::Left, Key::Backspace});

    EXPECT_TRUE(voice.tuplets.empty());
    EXPECT_EQ(eventTimes(*controller), (std::vector<Fraction>{{0, 1}, {1, 4}}));
}

TEST(ControllerTest, SpaceInAChordFinishesItThenInsertsARest)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});

    down(*controller, NoteC);
    down(*controller, NoteE);
    type(*controller, Key::Space);
    up(*controller, NoteC);
    down(*controller, NoteG);
    up(*controller, NoteE);
    up(*controller, NoteG);

    std::vector<std::size_t> sizes;
    for (auto &[time, event] : cursorVoice(*controller).events) {
        sizes.push_back(event->as<NoteEvent>().notes.size());
    }
    EXPECT_EQ(sizes, (std::vector<std::size_t>{2, 1}));
    EXPECT_EQ(eventTimes(*controller), (std::vector<Fraction>{{0, 1}, {1, 2}}));
    EXPECT_EQ(controller->editor->cursor.time, Fraction(3, 4));
}

TEST(ControllerTest, LessAndGreaterMoveTheOctaveOnEveryRow)
{
    auto controller = makeGuitarController();
    auto &editor = *controller->editor;

    type(*controller, Key::Greater, KeyModifier::Shift);
    EXPECT_EQ(editor.octave(), 5);
    // `<` is a key without Shift on a German keyboard.
    type(*controller, Key::Less);
    type(*controller, Key::Less, KeyModifier::Shift);
    EXPECT_EQ(editor.octave(), 3);
}

TEST(ControllerTest, ShiftUpAndDownDoNothingOnAStandardRow)
{
    auto controller = makeController();
    type(*controller, NoteC);

    type(*controller, Key::Up, KeyModifier::Shift);
    type(*controller, Key::Down, KeyModifier::Shift);
    type(*controller, Key::Up, KeyModifier::Shift);

    EXPECT_EQ(controller->editor->octave(), 4);
    EXPECT_EQ(chordPitches(*cursorVoice(*controller).events.begin()->second), (std::vector{Pitch{0, 4, NoteStep::C}}));
}

TEST(ControllerTest, GreaterAfterARestMovesOnlyTheOctave)
{
    auto controller = makeController();

    type(*controller, Key::Space);
    type(*controller, Key::Greater, KeyModifier::Shift);

    EXPECT_EQ(controller->editor->octave(), 5);
    controller->editor->undo();
    EXPECT_TRUE(cursorVoice(*controller).events.empty());
}

TEST(ControllerTest, HoldKeepsTheChordOpenUntilEnter)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});
    type(*controller, Key::H, KeyModifier::Shift);

    type(*controller, {NoteC, NoteE});

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(chordPitches(*events.begin()->second).size(), 2u);
    EXPECT_EQ(controller->editor->cursor.time, Fraction(0, 1));
    EXPECT_EQ(controller->statusText(), "Note value: quarter    Octave: 4    Voice: 1    Hold");

    type(*controller, Key::Enter);

    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));

    type(*controller, {NoteG, Key::Enter});

    EXPECT_EQ(events.size(), 2u);
}

TEST(ControllerTest, ChordInHoldSpansOctaves)
{
    auto controller = makeController();
    type(*controller, Key::H, KeyModifier::Shift);

    type(*controller, {NoteC, NoteG});
    type(*controller, Key::Greater, KeyModifier::Shift);
    type(*controller, {NoteC, NoteC, Key::Enter});

    std::vector<int> octaves;
    for (auto &pitch : chordPitches(*cursorVoice(*controller).events.begin()->second)) {
        octaves.push_back(pitch.octave);
    }
    EXPECT_EQ(octaves, (std::vector{4, 4, 5}));
}

TEST(ControllerTest, EscapeInHoldTakesTheChordOut)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter, NoteD});
    type(*controller, Key::H, KeyModifier::Shift);

    type(*controller, {NoteC, NoteE, Key::Escape});

    auto &events = cursorVoice(*controller).events;
    EXPECT_EQ(events.size(), 1u);
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));

    type(*controller, Key::Z, KeyModifier::Control);

    EXPECT_TRUE(events.empty());
}

TEST(ControllerTest, UndoInHoldTakesOutTheNoteAddedLast)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter, NoteD});
    type(*controller, Key::H, KeyModifier::Shift);

    type(*controller, {NoteC, NoteE, NoteG});
    type(*controller, Key::Z, KeyModifier::Control);

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 2u);
    auto &chord = *std::next(events.begin())->second;
    auto pitches = chordPitches(chord);
    ASSERT_EQ(pitches.size(), 2u);
    EXPECT_EQ(pitches[0].step, NoteStep::C);
    EXPECT_EQ(pitches[1].step, NoteStep::E);
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));

    // The arrows move the note added last before the one taken out.
    type(*controller, Key::Up);
    EXPECT_EQ(chordPitches(chord)[1].step, NoteStep::F);

    type(*controller, Key::Z, KeyModifier::Control);
    type(*controller, Key::Z, KeyModifier::Control);

    EXPECT_EQ(events.size(), 1u);
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));
    EXPECT_TRUE(controller->editor->hold);

    type(*controller, {NoteA, Key::Enter});

    ASSERT_EQ(events.size(), 2u);
    EXPECT_EQ(chordPitches(*std::next(events.begin())->second).size(), 1u);
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 2));
}

TEST(ControllerTest, UndoAfterEnterInHoldTakesOutTheWholeChord)
{
    auto controller = makeController();
    type(*controller, Key::H, KeyModifier::Shift);

    type(*controller, {NoteC, NoteE, NoteG, Key::Enter});
    type(*controller, Key::Z, KeyModifier::Control);

    EXPECT_TRUE(cursorVoice(*controller).events.empty());
}

TEST(ControllerTest, UndoWithKeysDownTakesOutTheNoteAddedLast)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});

    down(*controller, NoteC);
    down(*controller, NoteE);
    type(*controller, Key::Z, KeyModifier::Control);
    up(*controller, NoteE);

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(chordPitches(*events.begin()->second).size(), 1u);
    EXPECT_EQ(controller->editor->cursor.time, Fraction(0, 1));

    up(*controller, NoteC);

    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));
}

TEST(ControllerTest, TurningHoldOffFinishesAReleasedChord)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});
    type(*controller, Key::H, KeyModifier::Shift);
    type(*controller, NoteC);
    type(*controller, Key::H, KeyModifier::Shift);

    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));
    EXPECT_FALSE(controller->editor->hold);
}

TEST(ControllerTest, TabMakesTheChordBeforeLonger)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});

    down(*controller, NoteC);
    down(*controller, NoteE);
    up(*controller, NoteC);
    up(*controller, NoteE);
    type(*controller, {Key::Num8, Key::Tab});

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    auto &chord = events.begin()->second->as<NoteEvent>();
    EXPECT_EQ(chord.duration, Fraction(3, 8));
    EXPECT_EQ(chord.notes.size(), 2u);
    EXPECT_EQ(controller->editor->cursor.time, Fraction(3, 8));

    type(*controller, Key::Z, KeyModifier::Control);

    EXPECT_EQ(chord.duration, Fraction(1, 4));
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));
}

TEST(ControllerTest, TabInAChordFinishesItThenMakesItLonger)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});

    down(*controller, NoteC);
    type(*controller, Key::Tab);
    up(*controller, NoteC);

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events.begin()->second->duration, Fraction(1, 2));
}

TEST(ControllerTest, TabAfterATupletEntersATiedChord)
{
    auto controller = makeController();
    type(*controller, {Key::Num8, Key::Slash, Key::Num3, Key::Enter, NoteC, NoteD, NoteE});
    type(*controller, {Key::Num4, Key::Enter, Key::Tab});

    // A note cannot be one event in and out of a tuplet, so E is tied to a new E.
    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 4u);
    auto &last = std::prev(events.end())->second->as<NoteEvent>();
    EXPECT_EQ(last.time, Fraction(1, 4));
    EXPECT_EQ(last.notes[0]->pitch.step, NoteStep::E);
    EXPECT_TRUE(std::prev(events.end(), 2)->second->as<NoteEvent>().notes[0]->tied);
}

TEST(ControllerTest, TabWithoutAChordBeforeDoesNothing)
{
    auto controller = makeController();

    type(*controller, {Key::Num4, Key::Enter, NoteC, Key::Space, Key::Tab});

    EXPECT_EQ(cursorVoice(*controller).events.size(), 1u);
}

TEST(ControllerTest, SlurJoinsConsecutiveChords)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});
    type(*controller, Key::S, KeyModifier::Shift);
    type(*controller, {NoteC, NoteD, NoteE});

    auto &voice = cursorVoice(*controller);
    auto idAt = [&](Fraction time) { return voice.events.find(time)->second->id; };
    ASSERT_EQ(voice.slurs.size(), 1u);
    EXPECT_EQ(voice.slurs[0]->start, idAt({0, 1}));
    EXPECT_EQ(voice.slurs[0]->end, idAt({1, 2}));
    EXPECT_EQ(controller->statusText(), "Note value: quarter    Octave: 4    Voice: 1    Slur");

    type(*controller, Key::Z, KeyModifier::Control);

    ASSERT_EQ(voice.slurs.size(), 1u);
    EXPECT_EQ(voice.slurs[0]->end, idAt({1, 4}));

    type(*controller, Key::Z, KeyModifier::Control);

    EXPECT_TRUE(voice.slurs.empty());

    type(*controller, Key::Z, KeyModifier::Control | KeyModifier::Shift);
    type(*controller, Key::Z, KeyModifier::Control | KeyModifier::Shift);

    ASSERT_EQ(voice.slurs.size(), 1u);
    EXPECT_EQ(voice.slurs[0]->end, idAt({1, 2}));
}

TEST(ControllerTest, SlurMakesTheSamePitchesLongerAndGoesOn)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});
    type(*controller, Key::S, KeyModifier::Shift);
    type(*controller, {NoteC, NoteD, NoteD, NoteE});

    auto &voice = cursorVoice(*controller);
    EXPECT_EQ(eventTimes(*controller), (std::vector<Fraction>{{0, 1}, {1, 4}, {3, 4}}));
    auto eventAt = [&](Fraction time) { return voice.events.find(time)->second; };
    EXPECT_EQ(eventAt({1, 4})->duration, Fraction(1, 2));
    ASSERT_EQ(voice.slurs.size(), 1u);
    EXPECT_EQ(voice.slurs[0]->start, eventAt({0, 1})->id);
    EXPECT_EQ(voice.slurs[0]->end, eventAt({3, 4})->id);

    // Undo takes out E, then the length that the second D added.
    type(*controller, Key::Z, KeyModifier::Control);
    type(*controller, Key::Z, KeyModifier::Control);
    EXPECT_EQ(eventAt({1, 4})->duration, Fraction(1, 4));
    EXPECT_EQ(voice.slurs[0]->end, eventAt({1, 4})->id);
}

TEST(ControllerTest, RestBreaksTheSlur)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});
    type(*controller, Key::S, KeyModifier::Shift);
    type(*controller, {NoteC, Key::Space, NoteD});

    EXPECT_TRUE(cursorVoice(*controller).slurs.empty());
}

TEST(ControllerTest, ShiftVCyclesThroughTheFourVoices)
{
    auto controller = makeController();

    type(*controller, Key::V, KeyModifier::Shift);
    type(*controller, Key::V, KeyModifier::Shift);
    type(*controller, NoteC);

    auto &staff = *controller->editor->cursorStaff();
    EXPECT_EQ(controller->editor->cursor.voice, 2);
    EXPECT_EQ(staff.voices[2]->events.size(), 1u);
    EXPECT_TRUE(staff.voices[0]->events.empty());
    EXPECT_EQ(controller->statusText(), "Note value: whole    Octave: 4    Voice: 3");

    type(*controller, Key::V, KeyModifier::Shift);
    type(*controller, Key::V, KeyModifier::Shift);
    EXPECT_EQ(controller->editor->cursor.voice, 0);
}

TEST(ControllerTest, AltUpAndDownMoveBetweenStavesInScoreOrder)
{
    auto document = Document::newDocument();
    auto part = std::make_shared<Part>();
    part->id = ID::generate();
    document.addPart(part);
    for (int i = 0; i < 2; ++i) {
        auto staff = std::make_shared<Staff>();
        staff->id = ID::generate();
        document.addStaff(part, staff);
    }
    auto controller = test::makeController(std::move(document), {800, 400});
    type(*controller, Key::V, KeyModifier::Shift);

    std::vector<std::pair<int, int>> staves;
    for (int i = 0; i < 3; ++i) {
        type(*controller, Key::Down, KeyModifier::Alt);
        staves.push_back({controller->editor->cursor.part, controller->editor->cursor.staff});
    }
    EXPECT_EQ(staves, (std::vector<std::pair<int, int>>{{1, 0}, {1, 1}, {1, 1}}));
    EXPECT_EQ(controller->editor->cursor.voice, 1);

    type(*controller, Key::Up, KeyModifier::Alt);
    type(*controller, Key::Up, KeyModifier::Alt);

    EXPECT_EQ(controller->editor->cursor.part, 0);
    EXPECT_EQ(controller->editor->cursor.staff, 0);
}

TEST(ControllerTest, BackspaceDeletesTheChordBeforeTheCursor)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter, NoteC, NoteD, NoteE, Key::Backspace});

    EXPECT_EQ(eventTimes(*controller), (std::vector<Fraction>{{0, 1}, {1, 4}}));
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 2));

    type(*controller, {Key::Left, Key::Backspace});

    EXPECT_EQ(eventTimes(*controller), (std::vector<Fraction>{{0, 1}}));
    EXPECT_EQ(cursorVoice(*controller).events.begin()->second->as<NoteEvent>().notes[0]->pitch.step, NoteStep::D);
    EXPECT_EQ(controller->editor->cursor.time, Fraction(0, 1));

    type(*controller, Key::Z, KeyModifier::Control);

    EXPECT_EQ(eventTimes(*controller), (std::vector<Fraction>{{0, 1}, {1, 4}}));
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));
}

TEST(ControllerTest, DeleteDeletesTheChordAfterTheCursor)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter, NoteC, NoteD, NoteE, Key::Left, Key::Left, Key::Delete});

    auto &events = cursorVoice(*controller).events;
    EXPECT_EQ(eventTimes(*controller), (std::vector<Fraction>{{0, 1}, {1, 4}}));
    EXPECT_EQ(std::next(events.begin())->second->as<NoteEvent>().notes[0]->pitch.step, NoteStep::E);
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));
}

TEST(ControllerTest, BackspaceInAGapTakesOutTheRestBefore)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter, NoteC, Key::Space, NoteD, Key::Left, Key::Backspace});

    EXPECT_EQ(eventTimes(*controller), (std::vector<Fraction>{{0, 1}, {1, 4}}));
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));

    type(*controller, Key::Z, KeyModifier::Control);

    EXPECT_EQ(eventTimes(*controller), (std::vector<Fraction>{{0, 1}, {1, 2}}));
}

TEST(ControllerTest, DeleteInAGapTakesOutTheRestAfter)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter, NoteC, Key::Space, NoteD, Key::Left, Key::Left, Key::Delete});

    EXPECT_EQ(eventTimes(*controller), (std::vector<Fraction>{{0, 1}, {1, 4}}));
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));
}

TEST(ControllerTest, BackspaceAfterTheLastNoteOnlyMovesTheCursor)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter, NoteC, Key::Right, Key::Backspace});

    EXPECT_EQ(eventTimes(*controller), (std::vector<Fraction>{{0, 1}}));
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));
}

TEST(ControllerTest, DeletingAChordShortensItsSlurAndRemovesTiesToIt)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});
    type(*controller, Key::S, KeyModifier::Shift);
    type(*controller, {NoteC, NoteD, NoteE});
    auto &voice = cursorVoice(*controller);
    auto idAt = [&](Fraction time) { return voice.events.find(time)->second->id; };

    type(*controller, Key::Backspace);

    ASSERT_EQ(voice.slurs.size(), 1u);
    EXPECT_EQ(voice.slurs[0]->end, idAt({1, 4}));

    type(*controller, Key::Backspace);

    EXPECT_TRUE(voice.slurs.empty());

    type(*controller, Key::Z, KeyModifier::Control);
    type(*controller, Key::Z, KeyModifier::Control);

    ASSERT_EQ(voice.slurs.size(), 1u);
    EXPECT_EQ(voice.slurs[0]->start, idAt({0, 1}));
    EXPECT_EQ(voice.slurs[0]->end, idAt({1, 2}));
}

TEST(ControllerTest, EscapeClearsTheSelection)
{
    auto controller = makeController();
    type(*controller, {NoteC, Key::Escape});

    EXPECT_TRUE(controller->editor->selectedIDs.empty());
}

namespace {

std::vector<std::pair<Fraction, Fraction>> eventSpans(Controller &controller)
{
    std::vector<std::pair<Fraction, Fraction>> spans;
    for (auto &[time, event] : cursorVoice(controller).events) {
        spans.push_back({time, event->duration});
    }
    return spans;
}

}

TEST(ControllerTest, TupletValueStartsATupletAndFillsIt)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter, NoteC, NoteD, Key::Left});

    type(*controller, {Key::Num8, Key::Slash, Key::Num3, NoteE});

    // The triplet takes a quarter at once, and D moves after it.
    auto &tuplets = cursorVoice(*controller).tuplets;
    ASSERT_EQ(tuplets.size(), 1u);
    EXPECT_EQ(tuplets.begin()->second->time, Fraction(1, 4));
    EXPECT_EQ(tuplets.begin()->second->duration, Fraction(1, 4));
    EXPECT_EQ(eventSpans(*controller), (std::vector<std::pair<Fraction, Fraction>>{{{0, 1}, {1, 4}}, {{1, 4}, {1, 12}}, {{1, 2}, {1, 4}}}));
    EXPECT_EQ(controller->statusText(), "Note value: eighth 3:2    Octave: 4    Voice: 1");

    // A 16th of a triplet fills the same tuplet, and moves nothing.
    type(*controller, {Key::Num1, Key::Num6, Key::Slash, Key::Num3, NoteF, NoteG});

    EXPECT_EQ(eventSpans(*controller), (std::vector<std::pair<Fraction, Fraction>>{
                                           {{0, 1}, {1, 4}}, {{1, 4}, {1, 12}}, {{1, 3}, {1, 24}}, {{3, 8}, {1, 24}}, {{1, 2}, {1, 4}}}));
    EXPECT_EQ(tuplets.size(), 1u);
}

TEST(ControllerTest, FullTupletIsFollowedByANewOne)
{
    auto controller = makeController();
    type(*controller, {Key::Num8, Key::Slash, Key::Num3, NoteC, NoteD, NoteE, NoteF});

    auto &tuplets = cursorVoice(*controller).tuplets;
    ASSERT_EQ(tuplets.size(), 2u);
    EXPECT_EQ(std::next(tuplets.begin())->first, Fraction(1, 4));
}

TEST(ControllerTest, ChordWithoutRoomInATupletIsNotEntered)
{
    auto controller = makeController();
    type(*controller, {Key::Num8, Key::Slash, Key::Num3, NoteC});

    // No ratio, another ratio, and a value longer than the empty part.
    type(*controller, {Key::Num8, Key::Enter, NoteD});
    type(*controller, {Key::Num8, Key::Slash, Key::Num5, NoteD});
    type(*controller, {Key::Num2, Key::Slash, Key::Num3, NoteD});

    EXPECT_EQ(cursorVoice(*controller).events.size(), 1u);
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 12));
}

TEST(ControllerTest, DeletingInATupletLeavesItsPlaceUntilTheLastNote)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter, NoteC, NoteF, Key::Left});
    type(*controller, {Key::Num8, Key::Slash, Key::Num3, NoteD, NoteE});

    type(*controller, {Key::Left, Key::Backspace});

    // D leaves its place in the tuplet empty, and F stays.
    EXPECT_EQ(eventSpans(*controller), (std::vector<std::pair<Fraction, Fraction>>{{{0, 1}, {1, 4}}, {{1, 3}, {1, 12}}, {{1, 2}, {1, 4}}}));
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));

    type(*controller, {Key::Right, Key::Delete});

    // The tuplet goes with its last note, and F moves forward by the time of the tuplet.
    EXPECT_TRUE(cursorVoice(*controller).tuplets.empty());
    EXPECT_EQ(eventSpans(*controller), (std::vector<std::pair<Fraction, Fraction>>{{{0, 1}, {1, 4}}, {{1, 4}, {1, 4}}}));
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));

    type(*controller, Key::Z, KeyModifier::Control);

    EXPECT_EQ(cursorVoice(*controller).tuplets.size(), 1u);
    EXPECT_EQ(eventSpans(*controller), (std::vector<std::pair<Fraction, Fraction>>{{{0, 1}, {1, 4}}, {{1, 3}, {1, 12}}, {{1, 2}, {1, 4}}}));
}

TEST(ControllerTest, ArrowsInHoldMoveTheNoteAddedLast)
{
    auto controller = makeController();
    type(*controller, Key::H, KeyModifier::Shift);
    type(*controller, {NoteC, Key::Up, NoteE});
    type(*controller, Key::Up, KeyModifier::Control);
    type(*controller, Key::Enter);

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(chordPitches(*events.begin()->second), (std::vector<Pitch>{{1, 4, NoteStep::C}, {0, 5, NoteStep::E}}));

    type(*controller, Key::Z, KeyModifier::Control);

    EXPECT_TRUE(events.empty());
}

TEST(ControllerTest, SaveFinishesTheOpenChord)
{
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter});
    type(*controller, Key::H, KeyModifier::Shift);
    type(*controller, NoteC);
    ASSERT_TRUE(controller->editor->openChord);

    auto saved = controller->save(dir.filePath("document.json").toStdString());

    ASSERT_TRUE(saved) << saved.error();
    EXPECT_FALSE(controller->editor->openChord);
    EXPECT_FALSE(controller->editor->isModified());

    type(*controller, NoteE);

    EXPECT_EQ(cursorVoice(*controller).events.size(), 2u);
    EXPECT_TRUE(controller->editor->isModified());
}

TEST(ControllerTest, FailedSaveLeavesTheDocumentModified)
{
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter, NoteC});

    auto saved = controller->save(dir.filePath("missing/document.json").toStdString());

    EXPECT_FALSE(saved);
    EXPECT_TRUE(controller->editor->isModified());
}

namespace {

class RecordingResponder : public Responder {
public:
    std::vector<Action> actions;

    std::function<void(Responder &, const Action &)> respondsTo(const Action &action) override
    {
        return [this](Responder &, const Action &action) { actions.push_back(action); };
    }
};

}

TEST(ControllerTest, FileKeysGoToTheAppResponder)
{
    auto controller = makeController();
    auto app = std::make_shared<RecordingResponder>();
    controller->appResponder = app;

    type(*controller, Key::N, KeyModifier::Control);
    type(*controller, Key::O, KeyModifier::Control);
    type(*controller, Key::S, KeyModifier::Control);
    type(*controller, Key::S, KeyModifier::Control | KeyModifier::Shift);
    type(*controller, Key::W, KeyModifier::Control);

    EXPECT_EQ(app->actions, (std::vector<Action>{ActionNewDocument, ActionOpen, ActionSave, ActionSaveAs, ActionClose}));
    EXPECT_FALSE(controller->editor->slur);
}

TEST(ControllerTest, HeldFileKeyIsSentOnce)
{
    auto controller = makeController();
    auto app = std::make_shared<RecordingResponder>();
    controller->appResponder = app;

    send(*controller, KeyEventType::Down, Key::N, false, KeyModifier::Control);
    send(*controller, KeyEventType::Down, Key::N, true, KeyModifier::Control);
    send(*controller, KeyEventType::Up, Key::N, false, KeyModifier::Control);

    EXPECT_EQ(app->actions, std::vector<Action>{ActionNewDocument});
}

TEST(ControllerTest, ResizeScalesThePagesWithoutALayout)
{
    auto controller = Controller::create(std::make_shared<Document>(Document::newDocument()), test::font(), test::textFont());
    auto &window = *controller->window;
    // The paper has a gap on both sides.
    auto pageWidth = PageFormat::a4().size.width + LayoutInflater::PageGap * 2;
    window.setWindowSize({800, 600});
    window.layout();
    auto rootView = window.rootView;
    EXPECT_FLOAT_EQ(window.pixelPerEM, 800 / pageWidth);

    window.setWindowSize({400, 600});

    EXPECT_FLOAT_EQ(window.pixelPerEM, 400 / pageWidth);
    EXPECT_EQ(window.rootView, rootView);
}

TEST(ControllerTest, ScrollStaysWithinThePages)
{
    auto controller = test::makeController(Document::newDocument(), {800, 200});
    type(*controller, Key::Num1);
    for (int i = 0; i < 30; ++i) {
        type(*controller, NoteC);
    }
    auto &window = *controller->window;
    window.layout();
    ASSERT_GE(window.rootView->children.size(), 2u);
    // The tests show no paper, so the pages and the gaps between them are all there is.
    EXPECT_FLOAT_EQ(window.contentHeight(), window.rootView->frame.size.height);
    EXPECT_FLOAT_EQ(window.viewportHeight(), 20);

    window.scrollTo(-10);
    EXPECT_FLOAT_EQ(window.scrollTop(), 0);
    window.scrollTo(10000);
    EXPECT_FLOAT_EQ(window.scrollTop(), window.contentHeight() - window.viewportHeight());

    // A document with fewer pages cannot stay scrolled as far.
    for (int i = 0; i < 30; ++i) {
        type(*controller, Key::Backspace);
    }
    window.layout();
    EXPECT_FLOAT_EQ(window.scrollTop(), 0);
}

namespace {

// Lays out the window after every change of the document, as MainCanvas does.
class LayoutOnChange : public Document::Observer {
public:
    explicit LayoutOnChange(std::shared_ptr<Window> window)
        : window(window) {}

    void update(Document &, const ChangeSet &) override
    {
        if (auto locked = window.lock()) {
            locked->layout();
        }
    }

private:
    std::weak_ptr<Window> window;
};

// Whole notes over several pages, each of which is as high as the window.
struct ScrollingController {
    std::shared_ptr<Controller> controller = test::makeController(Document::newDocument(), {800, 200});
    std::shared_ptr<LayoutOnChange> layoutOnChange = std::make_shared<LayoutOnChange>(controller->window);

    ScrollingController()
    {
        controller->document->addObserver(layoutOnChange);
        type(*controller, Key::Num1);
        for (int i = 0; i < 40; ++i) {
            type(*controller, NoteC);
        }
    }

    Window &window() { return *controller->window; }

    bool showsCursor()
    {
        auto rect = window().cursorRect();
        auto top = window().pageFormat.size.height - window().scrollTop();
        return rect && rect->maxY() <= top && top - window().viewportHeight() <= rect->minY();
    }

    // The first measure of the first system on each page.
    std::vector<int> firstMeasuresOfPages()
    {
        std::vector<int> measures;
        for (auto &page : window().rootView->layout->children) {
            measures.push_back(page->children[0]->children[1]->as<MeasureLayout>().measureNumber);
        }
        return measures;
    }
};

}

TEST(ControllerTest, TypingScrollsToTheCursor)
{
    ScrollingController scrolling;

    EXPECT_GE(scrolling.window().rootView->children.size(), 3u);
    EXPECT_GT(scrolling.window().scrollTop(), 0);
    EXPECT_TRUE(scrolling.showsCursor());
}

TEST(ControllerTest, StartAndEndOfPieceMoveTheCursorAndScroll)
{
    ScrollingController scrolling;
    auto &controller = *scrolling.controller;

    type(controller, Key::Home, KeyModifier::Control);

    EXPECT_EQ(controller.editor->cursor.time, Fraction(0));
    EXPECT_FLOAT_EQ(scrolling.window().scrollTop(), 0);

    type(controller, Key::End, KeyModifier::Control);

    EXPECT_EQ(controller.editor->cursor.time, Fraction(40));
    EXPECT_TRUE(scrolling.showsCursor());
}

TEST(ControllerTest, PageDownMovesTheCursorAScreenDown)
{
    ScrollingController scrolling;
    auto &controller = *scrolling.controller;
    type(controller, Key::Home, KeyModifier::Control);
    auto pages = scrolling.firstMeasuresOfPages();
    ASSERT_GE(pages.size(), 3u);

    type(controller, Key::PageDown);

    // The window is as high as a page, so the cursor goes to the same place on the next page, and keeps its place on the screen.
    EXPECT_EQ(controller.editor->cursor.time, controller.document->timeTable.timeForMeasure(pages[1]));
    EXPECT_FLOAT_EQ(scrolling.window().scrollTop(), scrolling.window().pageFormat.size.height + LayoutInflater::PageGap);

    type(controller, Key::PageUp);

    EXPECT_EQ(controller.editor->cursor.time, Fraction(0));
    EXPECT_FLOAT_EQ(scrolling.window().scrollTop(), 0);
}

TEST(ControllerTest, PageDownStopsAtTheLastSystem)
{
    ScrollingController scrolling;
    auto &controller = *scrolling.controller;
    type(controller, Key::Home, KeyModifier::Control);
    auto lastPage = scrolling.firstMeasuresOfPages().back();

    for (int i = 0; i < 10; ++i) {
        type(controller, Key::PageDown);
    }

    EXPECT_EQ(controller.editor->cursor.time, controller.document->timeTable.timeForMeasure(lastPage));
    EXPECT_TRUE(scrolling.showsCursor());
}

TEST(ControllerTest, AltUpAndDownMoveBetweenRows)
{
    auto controller = makeTabController();
    auto &editor = *controller->editor;
    using Place = std::pair<int, StaffRow>;

    std::vector<Place> places;
    for (auto key : {Key::Down, Key::Down, Key::Down, Key::Down, Key::Up, Key::Up, Key::Up, Key::Up}) {
        type(*controller, key, KeyModifier::Alt);
        places.push_back({editor.cursor.part, editor.cursorRow()});
    }

    // The first part has a five-line staff, the guitar both rows, and the bass a tab row.
    auto first = Place(0, StaffRow::Standard);
    auto guitar = Place(1, StaffRow::Standard);
    auto guitarTab = Place(1, StaffRow::Tab);
    auto bass = Place(2, StaffRow::Tab);
    EXPECT_EQ(places, (std::vector{guitar, guitarTab, bass, bass, guitarTab, guitar, first, first}));
}

TEST(ControllerTest, UpAndDownOnATabRowChooseTheString)
{
    auto controller = makeTabController();
    auto &editor = *controller->editor;
    type(*controller, Key::Down, KeyModifier::Alt);
    type(*controller, NoteC);
    type(*controller, Key::Down, KeyModifier::Alt);

    for (int i = 0; i < 7; ++i) {
        type(*controller, Key::Down);
    }
    EXPECT_EQ(editor.cursorString(), 6);
    type(*controller, Key::Up);
    EXPECT_EQ(editor.cursorString(), 5);
    EXPECT_EQ(chordPitches(*cursorVoice(*controller).events.begin()->second)[0], (Pitch{0, 4, NoteStep::C}));

    // A bass has fewer strings.
    type(*controller, Key::Down, KeyModifier::Alt);
    EXPECT_EQ(editor.cursorString(), 4);
}

TEST(ControllerTest, StatusTellsTheRowOfAStaffWithATabRow)
{
    auto controller = makeTabController();
    EXPECT_EQ(controller->statusText(), "Note value: whole    Octave: 4    Voice: 1");

    type(*controller, Key::Down, KeyModifier::Alt);
    EXPECT_EQ(controller->statusText(), "Note value: whole    Octave: 4    Voice: 1    Row: standard");

    type(*controller, Key::Down, KeyModifier::Alt);
    type(*controller, Key::Down);
    EXPECT_EQ(controller->statusText(), "Note value: whole    Octave: 4    Voice: 1    Row: tab    String: 2");
}

TEST(ControllerTest, QStartsANoteValueOnEveryRow)
{
    auto controller = makeTabController();
    type(*controller, Key::Q);
    EXPECT_EQ(controller->statusText(), "Note value: whole    Typing:    Octave: 4    Voice: 1");
    type(*controller, {Key::Num8, Key::Enter});
    EXPECT_EQ(controller->editor->selectedNoteValue.base, NoteValueBase::eighth);

    type(*controller, Key::Down, KeyModifier::Alt);
    type(*controller, Key::Down, KeyModifier::Alt);
    type(*controller, {Key::Q, Key::Num1, Key::Num6, Key::Enter});
    EXPECT_EQ(controller->editor->selectedNoteValue.base, NoteValueBase::_16th);
}

TEST(ControllerTest, DigitsAloneTypeNoNoteValueOnATabRow)
{
    auto controller = makeTabController();
    type(*controller, Key::Down, KeyModifier::Alt);
    type(*controller, Key::Down, KeyModifier::Alt);
    type(*controller, {Key::Period, Key::Slash});
    EXPECT_EQ(controller->statusText(), "Note value: whole    Octave: 4    Voice: 1    Row: tab    String: 1");
}

TEST(ControllerTest, QWithoutANoteValueFailsToConfirm)
{
    auto controller = makeController();
    type(*controller, {Key::Q, Key::Enter});
    EXPECT_EQ(controller->statusText(), "Note value: whole    Typing: (no note value is typed)    Octave: 4    Voice: 1");

    type(*controller, Key::Backspace);
    EXPECT_EQ(controller->statusText(), "Note value: whole    Octave: 4    Voice: 1");
}

TEST(ControllerTest, FretEntersANoteOnTheStringOfTheCursor)
{
    auto controller = makeGuitarController();
    type(*controller, {Key::Q, Key::Num8, Key::Enter});
    type(*controller, Key::Num3);
    type(*controller, Key::Down);
    type(*controller, Key::Num0);

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 2u);
    EXPECT_EQ(chordPitches(*events.begin()->second), (std::vector<Pitch>{{0, 5, NoteStep::G}}));
    EXPECT_EQ(chordPitches(*std::next(events.begin())->second), (std::vector<Pitch>{{0, 4, NoteStep::B}}));
    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{1, 3}, {2, 0}}));
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 4));
}

TEST(ControllerTest, OneAndTwoWaitForASecondDigit)
{
    auto controller = makeGuitarController();
    type(*controller, {Key::Q, Key::Num8, Key::Enter});

    type(*controller, Key::Num1);
    EXPECT_TRUE(cursorVoice(*controller).events.empty());
    EXPECT_EQ(controller->statusText(), "Note value: eighth    Octave: 4    Voice: 1    Row: tab    String: 1    Fret: 1");
    type(*controller, Key::Num2);
    // Enter only confirms the fret, and Up confirms it before the string changes.
    type(*controller, {Key::Num1, Key::Enter, Key::Num2, Key::Num4, Key::Num2, Key::Up, Key::Num2, Key::Down});
    type(*controller, {Key::Num2, Key::Num0});

    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{1, 12}, {1, 1}, {1, 24}, {1, 2}, {1, 2}, {2, 20}}));
}

TEST(ControllerTest, FretPastTwentyFourIsRefused)
{
    auto controller = makeGuitarController();
    type(*controller, {Key::Num2, Key::Num5});

    EXPECT_TRUE(cursorVoice(*controller).events.empty());
    EXPECT_EQ(controller->statusText(), "Note value: whole    Octave: 4    Voice: 1    Row: tab    String: 1    25 is past the highest fret, 24");

    type(*controller, Key::Num3);
    EXPECT_EQ(controller->statusText(), "Note value: whole    Octave: 4    Voice: 1    Row: tab    String: 1");
}

TEST(ControllerTest, EscapeAndBackspaceTakeBackTheWaitingDigit)
{
    auto controller = makeGuitarController();
    type(*controller, Key::Num3);
    type(*controller, {Key::Num1, Key::Escape, Key::Num2, Key::Backspace});

    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{1, 3}}));
}

TEST(ControllerTest, FretsInHoldMakeAChord)
{
    auto controller = makeGuitarController();
    type(*controller, Key::H, KeyModifier::Shift);
    type(*controller, {Key::Num3, Key::Down, Key::Num0, Key::Down, Key::Num0});
    // A string plays one note, so a second fret on it takes the place of the first.
    type(*controller, {Key::Up, Key::Up, Key::Num1});
    // Enter confirms the waiting fret, and finishes the chord as after any fret.
    type(*controller, {Key::Down, Key::Down, Key::Down, Key::Num1, Key::Enter});

    auto &events = cursorVoice(*controller).events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(chordTabs(*events.begin()->second), (std::vector<TabPosition>{{2, 0}, {3, 0}, {1, 1}, {4, 1}}));
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 1));
}

TEST(ControllerTest, FretsAreSpelledByTheKey)
{
    auto spelled = [](int fifths, int string, std::initializer_list<Press> keys) {
        auto controller = makeGuitarController(fifths);
        for (int i = 1; i < string; ++i) {
            type(*controller, Key::Down);
        }
        type(*controller, keys);
        return chordPitches(*cursorVoice(*controller).events.begin()->second)[0];
    };

    // The G string: A sharp or B flat, and C sharp or D flat.
    EXPECT_EQ(spelled(-1, 3, {Key::Num3}), (Pitch{-1, 4, NoteStep::B}));
    EXPECT_EQ(spelled(0, 3, {Key::Num3}), (Pitch{1, 4, NoteStep::A}));
    EXPECT_EQ(spelled(0, 3, {Key::Num6}), (Pitch{1, 5, NoteStep::C}));
    EXPECT_EQ(spelled(-1, 3, {Key::Num6}), (Pitch{-1, 5, NoteStep::D}));
    // The open B string in F major needs a natural.
    EXPECT_EQ(spelled(-1, 2, {Key::Num0}), (Pitch{0, 4, NoteStep::B}));
}

TEST(ControllerTest, NoteKeysGetStrings)
{
    auto controller = makeTabController();
    type(*controller, Key::Down, KeyModifier::Alt);
    type(*controller, {Key::Num8, NoteC, NoteD, NoteE});

    // D is an open string, so the hand stays at the C for the E.
    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{5, 3}, {4, 0}, {4, 2}}));
}

TEST(ControllerTest, NoteKeysOnATabRowGetStrings)
{
    auto controller = makeGuitarController();
    type(*controller, NoteG);

    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{3, 0}}));
}

TEST(ControllerTest, ChordOfNoteKeysGetsStringsAsAWhole)
{
    auto controller = makeTabController();
    type(*controller, Key::Down, KeyModifier::Alt);
    type(*controller, Key::H, KeyModifier::Shift);
    type(*controller, {NoteC, NoteE, NoteG});
    type(*controller, Key::Greater, KeyModifier::Shift);
    type(*controller, {NoteC, NoteE, Key::Enter});

    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{5, 3}, {4, 2}, {3, 0}, {2, 1}, {1, 0}}));
}

TEST(ControllerTest, FretInAChordKeepsItsString)
{
    auto controller = makeGuitarController();
    type(*controller, Key::H, KeyModifier::Shift);
    type(*controller, {Key::Down, Key::Down, Key::Down, Key::Num7});
    // E4 would take the D string, which the fret has.
    type(*controller, NoteE);
    type(*controller, Key::Enter);

    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{4, 7}, {5, 7}}));
}

TEST(ControllerTest, PitchMoveKeepsTheStringWhileItCan)
{
    auto controller = makeTabController();
    type(*controller, Key::Down, KeyModifier::Alt);
    type(*controller, NoteC);
    type(*controller, Key::Up);
    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{5, 4}}));

    // C sharp 3 is below the lowest string.
    type(*controller, Key::Down, KeyModifier::Control);
    EXPECT_FALSE(cursorVoice(*controller).events.begin()->second->as<NoteEvent>().notes[0]->tab);
    type(*controller, Key::Up, KeyModifier::Control);
    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{5, 4}}));

    // An octave up is past the A string at fret 16, which is still on it.
    type(*controller, Key::Up, KeyModifier::Control);
    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{5, 16}}));

    // The moves join one undo step, which takes the note back to its string and fret.
    type(*controller, Key::Z, KeyModifier::Control);
    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{5, 3}}));
}

TEST(ControllerTest, TieKeepsTheStrings)
{
    auto controller = makeGuitarController();
    type(*controller, {Key::Q, Key::Num4, Key::Enter});
    type(*controller, {Key::Down, Key::Num5});
    type(*controller, {Key::Q, Key::Num8, Key::Slash, Key::Num3, Key::Enter, Key::Tab});

    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{2, 5}, {2, 5}}));
}

TEST(ControllerTest, ShiftUpAndDownMoveANoteToAnotherString)
{
    auto controller = makeGuitarController();
    type(*controller, Key::Num0);
    for (int i = 0; i < 3; ++i) {
        type(*controller, Key::Down, KeyModifier::Shift);
    }
    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{4, 14}}));
    EXPECT_EQ(controller->editor->cursorString(), 4);
    type(*controller, Key::Up, KeyModifier::Shift);
    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{3, 9}}));

    // The moves join one undo step, which takes the cursor back too.
    type(*controller, Key::Z, KeyModifier::Control);
    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{1, 0}}));
    EXPECT_EQ(controller->editor->cursorString(), 1);
    EXPECT_EQ(controller->editor->cursor.time, Fraction(1, 1));
}

TEST(ControllerTest, MoveToAStringSkipsTheStringsOfTheChord)
{
    auto controller = makeGuitarController();
    type(*controller, Key::H, KeyModifier::Shift);
    // E5 on the B string, and B4 on the G string.
    type(*controller, {Key::Down, Key::Num5, Key::Down, Key::Num4, Key::Enter});
    type(*controller, Key::Up);

    type(*controller, Key::Down, KeyModifier::Shift);
    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{4, 14}, {3, 4}}));
    EXPECT_EQ(controller->editor->cursorString(), 4);

    type(*controller, Key::Up, KeyModifier::Shift);
    type(*controller, Key::Up, KeyModifier::Shift);
    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{1, 0}, {3, 4}}));
}

TEST(ControllerTest, MoveToAStringTellsWhyItCannot)
{
    auto controller = makeGuitarController();
    type(*controller, Key::Num0);
    type(*controller, Key::Up, KeyModifier::Shift);
    EXPECT_EQ(controller->statusText(), "Note value: whole    Octave: 4    Voice: 1    Row: tab    String: 1    No string above plays the note");

    type(*controller, Key::Down);
    type(*controller, Key::Down, KeyModifier::Shift);
    EXPECT_EQ(controller->statusText(), "Note value: whole    Octave: 4    Voice: 1    Row: tab    String: 2    No note on string 2");
    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{1, 0}}));
}

TEST(ControllerTest, NoteMovedInAnOpenChordKeepsItsString)
{
    auto controller = makeGuitarController();
    type(*controller, Key::H, KeyModifier::Shift);
    type(*controller, NoteC);
    for (int i = 0; i < 4; ++i) {
        type(*controller, Key::Down);
    }
    type(*controller, Key::Down, KeyModifier::Shift);
    // The G chooses the strings again, and the moved C keeps its string.
    type(*controller, {NoteG, Key::Enter});

    EXPECT_EQ(voiceTabs(*controller), (std::vector<TabPosition>{{6, 8}, {3, 0}}));
}

TEST(ControllerTest, UndoInAChordBringsBackANoteThatAFretReplaced)
{
    auto controller = makeGuitarController();
    type(*controller, Key::H, KeyModifier::Shift);
    type(*controller, {Key::Num3, Key::Down, Key::Num0, Key::Up, Key::Num5});
    EXPECT_EQ(chordTabs(*cursorVoice(*controller).events.begin()->second), (std::vector<TabPosition>{{2, 0}, {1, 5}}));

    type(*controller, Key::Z, KeyModifier::Control);
    EXPECT_EQ(chordTabs(*cursorVoice(*controller).events.begin()->second), (std::vector<TabPosition>{{1, 3}, {2, 0}}));
    // The fret on the B string is again the note added last.
    type(*controller, Key::Z, KeyModifier::Control);
    EXPECT_EQ(chordTabs(*cursorVoice(*controller).events.begin()->second), (std::vector<TabPosition>{{1, 3}}));
}

TEST(ControllerTest, UndoInAChordTakesBackAMoveToAString)
{
    auto controller = makeGuitarController();
    type(*controller, Key::H, KeyModifier::Shift);
    type(*controller, {Key::Num0, Key::Down, Key::Num0});
    type(*controller, Key::Up);
    type(*controller, Key::Down, KeyModifier::Shift);
    type(*controller, Key::Down, KeyModifier::Shift);
    EXPECT_EQ(chordTabs(*cursorVoice(*controller).events.begin()->second), (std::vector<TabPosition>{{4, 14}, {2, 0}}));

    // Each move is a step of its own.
    type(*controller, Key::Z, KeyModifier::Control);
    EXPECT_EQ(chordTabs(*cursorVoice(*controller).events.begin()->second), (std::vector<TabPosition>{{3, 9}, {2, 0}}));
    EXPECT_EQ(controller->editor->cursorString(), 3);
    type(*controller, Key::Z, KeyModifier::Control);
    type(*controller, Key::Z, KeyModifier::Control);
    EXPECT_EQ(chordTabs(*cursorVoice(*controller).events.begin()->second), (std::vector<TabPosition>{{1, 0}}));
    EXPECT_TRUE(controller->editor->openChord);
}

TEST(ControllerTest, NotationFieldChangesTheStaffOfTheCursor)
{
    auto controller = makeController();
    auto &staff = *controller->document->parts[0]->staffs[0];

    // Without strings, the field stays open and shows why.
    typeField(*controller, Key::N, {Key::T});
    EXPECT_NE(controller->statusText().find("no strings"), std::string::npos);
    type(*controller, Key::Escape);

    typeField(*controller, Key::I, {Key::G});
    typeField(*controller, Key::N, {Key::T});
    EXPECT_EQ(staff.notation, StaffNotation::Tab);

    // An open chord is finished first, and is an undo step of its own.
    type(*controller, Key::H, KeyModifier::Shift);
    type(*controller, {NoteC, NoteE});
    typeField(*controller, Key::N, {Key::S});
    EXPECT_EQ(staff.notation, StaffNotation::Standard);
    EXPECT_FALSE(controller->editor->openChord);

    type(*controller, Key::Z, KeyModifier::Control);
    EXPECT_EQ(staff.notation, StaffNotation::Tab);
    EXPECT_EQ(cursorVoice(*controller).events.size(), 1u);
}

namespace {

template <typename T>
std::vector<Fraction> timesOf(const std::map<Fraction, std::shared_ptr<T>> &changes)
{
    std::vector<Fraction> times;
    for (auto &[time, change] : changes) {
        times.push_back(time);
    }
    return times;
}

}

TEST(ControllerTest, TimeSignatureGoesToTheStartOfTheMeasureOfTheCursor)
{
    auto controller = makeController();
    type(*controller, {Key::Num4, Key::Enter, NoteC, NoteD, NoteE, NoteF, NoteG});

    type(*controller, Key::M, KeyModifier::Shift);
    type(*controller, {Key::Num3, Key::Slash, Key::Num4});
    EXPECT_EQ(controller->statusText(), "Note value: quarter    Time signature: 3/4    Octave: 4    Voice: 1");
    type(*controller, Key::Enter);

    auto &timeSignatures = controller->document->timeTable.timeSignatures;
    ASSERT_EQ(timesOf(timeSignatures), (std::vector{Fraction(0), Fraction(1)}));
    EXPECT_EQ(timeSignatures.at(Fraction(1))->count, 3);
    EXPECT_EQ(controller->statusText(), "Note value: quarter    Octave: 4    Voice: 1");

    type(*controller, Key::Z, KeyModifier::Control);
    EXPECT_EQ(timesOf(timeSignatures), (std::vector{Fraction(0)}));
}

TEST(ControllerTest, ValueInEffectBeforeRemovesTheOneThere)
{
    auto controller = makeController();
    type(*controller, {Key::Space, Key::Space, Key::Left});
    auto &timeSignatures = controller->document->timeTable.timeSignatures;

    typeField(*controller, Key::M, {Key::Num3, Key::Slash, Key::Num4});
    ASSERT_EQ(timesOf(timeSignatures), (std::vector{Fraction(0), Fraction(1)}));
    typeField(*controller, Key::M, {Key::Num4, Key::Slash, Key::Num4});
    EXPECT_EQ(timesOf(timeSignatures), (std::vector{Fraction(0)}));

    // At the start of the piece, nothing is before, so the one there is replaced.
    type(*controller, Key::Home, KeyModifier::Control);
    typeField(*controller, Key::M, {Key::Num2, Key::Slash, Key::Num4});
    EXPECT_EQ(timesOf(timeSignatures), (std::vector{Fraction(0)}));
    EXPECT_EQ(timeSignatures.at(Fraction(0))->count, 2);
}

TEST(ControllerTest, ChangesAfterANewTimeSignatureKeepTheirMeasures)
{
    auto controller = makeController();
    auto &document = *controller->document;
    type(*controller, {Key::Space, Key::Space, Key::Space, Key::Space});

    // A key signature in measure 3, a double barline at its end, and 2/4 in measure 4.
    type(*controller, Key::Home, KeyModifier::Control);
    type(*controller, Key::Right, KeyModifier::Control);
    type(*controller, Key::Right, KeyModifier::Control);
    typeField(*controller, Key::K, {Key::Minus, Key::E});
    type(*controller, Key::Right);
    typeField(*controller, Key::B, {Key::D});
    typeField(*controller, Key::M, {Key::Num2, Key::Slash, Key::Num4});
    ASSERT_EQ(timesOf(document.keySignatures), (std::vector{Fraction(2)}));
    ASSERT_EQ(timesOf(document.barlines), (std::vector{Fraction(2)}));
    ASSERT_EQ(timesOf(document.timeTable.timeSignatures), (std::vector{Fraction(0), Fraction(3)}));

    // 3/4 in measure 2 makes measures 2 and 3 shorter by a quarter each.
    type(*controller, Key::Home, KeyModifier::Control);
    type(*controller, Key::Right, KeyModifier::Control);
    typeField(*controller, Key::M, {Key::Num3, Key::Slash, Key::Num4});
    EXPECT_EQ(timesOf(document.timeTable.timeSignatures), (std::vector{Fraction(0), Fraction(1), Fraction(5, 2)}));
    EXPECT_EQ(timesOf(document.keySignatures), (std::vector{Fraction(7, 4)}));
    EXPECT_EQ(timesOf(document.barlines), (std::vector{Fraction(7, 4)}));
    EXPECT_EQ(document.keySignatures.at(Fraction(7, 4))->fifths, -3);
    EXPECT_EQ(document.barlines.at(Fraction(7, 4))->barline, BarlineType::_double);
    EXPECT_EQ(document.timeTable.timeSignatures.at(Fraction(5, 2))->count, 2);

    type(*controller, Key::Z, KeyModifier::Control);
    EXPECT_EQ(timesOf(document.timeTable.timeSignatures), (std::vector{Fraction(0), Fraction(3)}));
    EXPECT_EQ(timesOf(document.keySignatures), (std::vector{Fraction(2)}));
    EXPECT_EQ(timesOf(document.barlines), (std::vector{Fraction(2)}));

    type(*controller, Key::Z, KeyModifier::Control | KeyModifier::Shift);
    EXPECT_EQ(timesOf(document.timeTable.timeSignatures), (std::vector{Fraction(0), Fraction(1), Fraction(5, 2)}));
    EXPECT_EQ(timesOf(document.keySignatures), (std::vector{Fraction(7, 4)}));
}

TEST(ControllerTest, KeySignatureFieldTakesTheNameOfTheMajorKey)
{
    auto controller = makeController();
    auto &keySignatures = controller->document->keySignatures;
    type(*controller, {Key::Space, Key::Space});

    type(*controller, Key::Home, KeyModifier::Control);
    typeField(*controller, Key::K, {Key::Minus, Key::E});
    ASSERT_EQ(timesOf(keySignatures), (std::vector{Fraction(0)}));
    EXPECT_EQ(keySignatures.at(Fraction(0))->fifths, -3);

    type(*controller, Key::Right, KeyModifier::Control);
    typeField(*controller, Key::K, {Key::G});
    ASSERT_EQ(timesOf(keySignatures), (std::vector{Fraction(0), Fraction(1)}));
    typeField(*controller, Key::K, {Key::Minus, Key::E});
    EXPECT_EQ(timesOf(keySignatures), (std::vector{Fraction(0)}));
}

TEST(ControllerTest, ClefGoesToTheTimeOfTheCursor)
{
    auto controller = makeController();
    auto &clefEvents = controller->editor->cursorStaff()->clefEvents;
    type(*controller, {Key::Num4, Key::Enter, NoteC, NoteD});

    typeField(*controller, Key::C, {Key::F});
    ASSERT_EQ(timesOf(clefEvents), (std::vector{Fraction(0), Fraction(1, 2)}));
    EXPECT_EQ(clefEvents.at(Fraction(1, 2))->sign, ClefSign::F);
    EXPECT_EQ(controller->editor->octave(), 3);

    typeField(*controller, Key::C, {Key::C, Key::Num4});
    EXPECT_EQ(clefEvents.at(Fraction(1, 2))->sign, ClefSign::C);
    EXPECT_EQ(clefEvents.at(Fraction(1, 2))->staffPosition, 2);

    typeField(*controller, Key::C, {Key::G});
    EXPECT_EQ(timesOf(clefEvents), (std::vector{Fraction(0)}));
}

TEST(ControllerTest, BarlineIsTheFirstOneAtTheCursorOrAfterIt)
{
    auto controller = makeController();
    auto &barlines = controller->document->barlines;
    type(*controller, {Key::Space, Key::Space});

    // At the end of the piece, the barline before the cursor ends measure 2, and is stored at its start.
    typeField(*controller, Key::B, {Key::F});
    ASSERT_EQ(timesOf(barlines), (std::vector{Fraction(1)}));
    EXPECT_EQ(barlines.at(Fraction(1))->barline, BarlineType::final);

    type(*controller, Key::Home, KeyModifier::Control);
    typeField(*controller, Key::B, {Key::D});
    EXPECT_EQ(timesOf(barlines), (std::vector{Fraction(0), Fraction(1)}));

    typeField(*controller, Key::B, {Key::R});
    EXPECT_EQ(timesOf(barlines), (std::vector{Fraction(1)}));
}

TEST(ControllerTest, FieldKeepsKeysThatAreNotValidAndEscapeCancelsIt)
{
    auto controller = makeController();

    typeField(*controller, Key::M, {Key::Num3, Key::Slash, Key::Num3});
    EXPECT_EQ(controller->statusText(), "Note value: whole    Time signature: 3/3 (3/3 is not a time signature)    Octave: 4    Voice: 1");

    type(*controller, {Key::Backspace, Key::Num4, Key::Enter});
    EXPECT_EQ(controller->document->timeTable.timeSignatures.at(Fraction(0))->count, 3);

    // The keys of a field are its text, and enter no note.
    type(*controller, Key::K, KeyModifier::Shift);
    type(*controller, {Key::C, Key::Escape});
    EXPECT_TRUE(cursorVoice(*controller).events.empty());
    EXPECT_TRUE(controller->document->keySignatures.empty());
    EXPECT_EQ(controller->statusText(), "Note value: whole    Octave: 4    Voice: 1");
}

TEST(ControllerTest, KeysAddMoveAndRemoveParts)
{
    auto controller = makeController();
    auto &parts = controller->document->parts;
    auto names = [&] {
        std::vector<std::string> result;
        for (auto &part : parts) {
            result.push_back(part->name);
        }
        return result;
    };

    typeField(*controller, Key::I, {Key::G});
    typeField(*controller, Key::P, {Key::B});
    typeField(*controller, Key::O, {Key::K});
    EXPECT_EQ(names(), (std::vector<std::string>{"Guitar", "Keyboard", "Bass"}));

    type(*controller, Key::Up, KeyModifier::Alt | KeyModifier::Shift);
    EXPECT_EQ(names(), (std::vector<std::string>{"Keyboard", "Guitar", "Bass"}));
    type(*controller, Key::Down, KeyModifier::Alt | KeyModifier::Shift);
    EXPECT_EQ(names(), (std::vector<std::string>{"Guitar", "Keyboard", "Bass"}));

    type(*controller, Key::Backspace, KeyModifier::Alt | KeyModifier::Shift);
    EXPECT_EQ(names(), (std::vector<std::string>{"Guitar", "Bass"}));

    // Held down, the key removes one part.
    down(*controller, Key::Delete, KeyModifier::Alt | KeyModifier::Shift);
    send(*controller, KeyEventType::Down, Key::Delete, true, KeyModifier::Alt | KeyModifier::Shift);
    EXPECT_EQ(names(), (std::vector<std::string>{"Guitar"}));

    // The last part stays, and the status bar says why.
    type(*controller, Key::Delete, KeyModifier::Alt | KeyModifier::Shift);
    EXPECT_EQ(parts.size(), 1u);
    EXPECT_NE(controller->statusText().find("The last part cannot be removed"), std::string::npos);
}

TEST(ControllerTest, MovingAPartFinishesTheOpenChordFirst)
{
    auto controller = makeController();
    typeField(*controller, Key::P, {Key::V});
    type(*controller, Key::H, KeyModifier::Shift);
    type(*controller, {NoteC, NoteE});
    type(*controller, Key::Up, KeyModifier::Alt | KeyModifier::Shift);
    EXPECT_FALSE(controller->editor->openChord);
    EXPECT_EQ(controller->document->parts[0]->name, "Vocals");
    EXPECT_EQ(chordPitches(*cursorVoice(*controller).events.begin()->second).size(), 2u);
}

TEST(ControllerTest, FieldFinishesTheOpenChordFirst)
{
    auto controller = makeController();
    type(*controller, Key::H, KeyModifier::Shift);
    type(*controller, {NoteC, NoteE});

    typeField(*controller, Key::M, {Key::Num3, Key::Slash, Key::Num4});

    EXPECT_FALSE(controller->editor->openChord);
    EXPECT_EQ(cursorVoice(*controller).events.size(), 1u);
    // The finished whole note moved the cursor to measure 2.
    EXPECT_EQ(controller->document->timeTable.timeSignatures.at(Fraction(1))->count, 3);
}

TEST(ControllerTest, ClefFromATabRowGoesToTheStaff)
{
    auto controller = makeGuitarController();

    typeField(*controller, Key::C, {Key::F});

    auto &clefEvents = controller->editor->cursorStaff()->clefEvents;
    EXPECT_EQ(clefEvents.at(Fraction(0))->sign, ClefSign::F);
}
