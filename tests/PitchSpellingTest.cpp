#include "core/PitchSpelling.h"
#include "core/Document.h"

#include <gtest/gtest.h>

namespace {

int noAlter(NoteStep, int)
{
    return 0;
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

    auto up = spellPitch(d4 + 1, 1, noAlter);
    EXPECT_EQ(up.step, NoteStep::D);
    EXPECT_EQ(up.alter, 1);

    auto down = spellPitch(d4 + 1, -1, noAlter);
    EXPECT_EQ(down.step, NoteStep::E);
    EXPECT_EQ(down.alter, -1);

    auto natural = spellPitch(d4, 1, noAlter);
    EXPECT_EQ(natural.step, NoteStep::D);
    EXPECT_EQ(natural.alter, 0);
}

TEST(PitchSpellingTest, PrefersTheSpellingThatNeedsNoAccidental)
{
    // In B flat major, A up is B flat, not A sharp.
    auto bFlatMajor = [](NoteStep step, int) { return step == NoteStep::B || step == NoteStep::E ? -1 : 0; };
    auto pitch = spellPitch(semitones({0, 4, NoteStep::A}) + 1, 1, bFlatMajor);

    EXPECT_EQ(pitch.step, NoteStep::B);
    EXPECT_EQ(pitch.alter, -1);
    EXPECT_EQ(pitch.octave, 4);
}

TEST(PitchSpellingTest, KeepsTheOctaveOfTheStepAcrossC)
{
    auto pitch = spellPitch(semitones({0, 4, NoteStep::C}) - 1, -1, noAlter);

    EXPECT_EQ(pitch.step, NoteStep::B);
    EXPECT_EQ(pitch.octave, 3);
}
