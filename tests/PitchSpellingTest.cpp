#include "core/PitchSpelling.h"
#include "core/Document.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace {

int noAlter(NoteStep, int)
{
    return 0;
}

int cMajor(NoteStep)
{
    return 0;
}

std::shared_ptr<Staff> staffWith(Document &document, int fifths, const std::vector<Pitch> &quarters)
{
    document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(0, 1), int16_t(fifths)));
    auto staff = document.parts[0]->staffs[0];
    auto time = Fraction(0, 1);
    for (auto &pitch : quarters) {
        auto event = std::make_shared<NoteEvent>();
        event->id = ID::generate();
        event->time = time;
        event->duration = Fraction(1, 4);
        auto note = std::make_shared<Note>();
        note->id = ID::generate();
        note->pitch = pitch;
        event->notes.push_back(note);
        document.insertEvent(staff->voices[0], event);
        time += event->duration;
    }
    document.notify();
    return staff;
}

}

TEST(PitchSpellingTest, SemitonesCountFromC0)
{
    EXPECT_EQ(semitones({0, 0, NoteStep::C}), 0);
    EXPECT_EQ(semitones({0, 4, NoteStep::A}), 57);
    EXPECT_EQ(semitones({1, 3, NoteStep::B}), semitones({0, 4, NoteStep::C}));
}

TEST(PitchSpellingTest, PrefersANaturalThenASharpUpOrAFlatDown)
{
    auto d4 = semitones({0, 4, NoteStep::D});

    auto up = spellPitch(d4 + 1, 1, noAlter, cMajor);
    EXPECT_EQ(up.step, NoteStep::D);
    EXPECT_EQ(up.alter, 1);

    auto down = spellPitch(d4 + 1, -1, noAlter, cMajor);
    EXPECT_EQ(down.step, NoteStep::E);
    EXPECT_EQ(down.alter, -1);

    auto natural = spellPitch(d4, 1, noAlter, cMajor);
    EXPECT_EQ(natural.step, NoteStep::D);
    EXPECT_EQ(natural.alter, 0);
}

TEST(PitchSpellingTest, PrefersTheSpellingThatNeedsNoAccidental)
{
    // In B flat major, A up is B flat, not A sharp.
    auto bFlatMajor = [](NoteStep step) { return step == NoteStep::B || step == NoteStep::E ? -1 : 0; };
    auto inEffect = [&](NoteStep step, int) { return bFlatMajor(step); };
    auto pitch = spellPitch(semitones({0, 4, NoteStep::A}) + 1, 1, inEffect, bFlatMajor);

    EXPECT_EQ(pitch.step, NoteStep::B);
    EXPECT_EQ(pitch.alter, -1);
    EXPECT_EQ(pitch.octave, 4);
}

TEST(PitchSpellingTest, KeepsTheOctaveOfTheStepAcrossC)
{
    auto pitch = spellPitch(semitones({0, 4, NoteStep::C}) - 1, -1, noAlter, cMajor);

    EXPECT_EQ(pitch.step, NoteStep::B);
    EXPECT_EQ(pitch.octave, 3);
}

TEST(PitchSpellingTest, UsualPitchTakesTheKeyThenANaturalThenItsKindOfAccidental)
{
    auto spelled = [](int fifths, Pitch sounding) {
        auto document = Document::newDocument();
        auto staff = staffWith(document, fifths, {});
        return usualPitch(document, *staff, Fraction(0, 1), semitones(sounding));
    };

    auto aSharp = Pitch{1, 4, NoteStep::A};
    auto cSharp = Pitch{1, 4, NoteStep::C};
    EXPECT_EQ(spelled(0, aSharp), aSharp);
    EXPECT_EQ(spelled(-1, aSharp), (Pitch{-1, 4, NoteStep::B}));
    EXPECT_EQ(spelled(-1, cSharp), (Pitch{-1, 4, NoteStep::D}));
    EXPECT_EQ(spelled(-1, {0, 4, NoteStep::B}), (Pitch{0, 4, NoteStep::B}));
}

TEST(PitchSpellingTest, UsualPitchTakesTheAccidentalsOfTheMeasure)
{
    auto spelledAfter = [](const Pitch &before, Fraction time, Pitch sounding) {
        auto document = Document::newDocument();
        auto staff = staffWith(document, 0, {before});
        return usualPitch(document, *staff, time, semitones(sounding));
    };

    auto cSharp = Pitch{1, 4, NoteStep::C};
    auto dFlat = Pitch{-1, 4, NoteStep::D};
    EXPECT_EQ(spelledAfter(dFlat, {1, 4}, cSharp), dFlat);
    // An accidental holds in its own octave, and until the barline.
    EXPECT_EQ(spelledAfter(dFlat, {1, 4}, {1, 5, NoteStep::C}), (Pitch{1, 5, NoteStep::C}));
    EXPECT_EQ(spelledAfter(dFlat, {1, 1}, cSharp), cSharp);
}

TEST(PitchSpellingTest, AccidentalOfTheMeasureWinsWhenTwoSpellingsNeedNone)
{
    auto document = Document::newDocument();
    auto eSharp = Pitch{1, 4, NoteStep::E};
    auto bSharp = Pitch{1, 3, NoteStep::B};
    auto staff = staffWith(document, 0, {eSharp, bSharp});

    EXPECT_EQ(usualPitch(document, *staff, {1, 2}, semitones({0, 4, NoteStep::F})), eSharp);
    EXPECT_EQ(usualPitch(document, *staff, {1, 2}, semitones({0, 4, NoteStep::C})), bSharp);
}

TEST(PitchSpellingTest, RespellingGoesFromLetterToLetterUpToADoubleAccidental)
{
    auto document = Document::newDocument();
    auto staff = staffWith(document, 0, {{1, 4, NoteStep::E}});
    auto note = staff->voices[0]->events.begin()->second->as<NoteEvent>().notes[0];
    auto respell = [&](Spelling spelling) {
        document.setPitch(note, respelledPitch(document, *note, spelling));
        return note->pitch;
    };

    EXPECT_EQ(respell(Spelling::LetterAbove), (Pitch{0, 4, NoteStep::F}));
    EXPECT_EQ(respell(Spelling::LetterAbove), (Pitch{-2, 4, NoteStep::G}));
    EXPECT_EQ(respell(Spelling::LetterAbove), (Pitch{-2, 4, NoteStep::G}));
    EXPECT_EQ(respell(Spelling::Usual), (Pitch{0, 4, NoteStep::F}));
    EXPECT_EQ(respell(Spelling::LetterBelow), (Pitch{1, 4, NoteStep::E}));

    // The octave belongs to the letter name.
    document.setPitch(note, {0, 4, NoteStep::C});
    EXPECT_EQ(respell(Spelling::LetterBelow), (Pitch{1, 3, NoteStep::B}));
    EXPECT_EQ(respell(Spelling::LetterAbove), (Pitch{0, 4, NoteStep::C}));
}
