#include "core/NoteValueInput.h"
#include "core/Document.h"
#include "core/Type.h"

#include <gtest/gtest.h>

TEST(NoteValueInputTest, ReadsTheBaseValueFromItsDenominator)
{
    EXPECT_EQ(parseNoteValue("1")->base, NoteValueBase::whole);
    EXPECT_EQ(parseNoteValue("4")->base, NoteValueBase::quarter);
    EXPECT_EQ(parseNoteValue("16")->base, NoteValueBase::_16th);
    EXPECT_EQ(parseNoteValue("128")->base, NoteValueBase::_128th);
    EXPECT_EQ(parseNoteValue("16")->time, Fraction(1, 16));
}

TEST(NoteValueInputTest, AddsHalfOfTheValueBeforeForEachDot)
{
    auto dotted = parseNoteValue("4.");
    ASSERT_TRUE(dotted);
    EXPECT_EQ(dotted->dots, 1);
    EXPECT_EQ(dotted->time, Fraction(3, 8));

    auto doubleDotted = parseNoteValue("4..");
    ASSERT_TRUE(doubleDotted);
    EXPECT_EQ(doubleDotted->dots, 2);
    EXPECT_EQ(doubleDotted->time, Fraction(7, 16));
}

TEST(NoteValueInputTest, RejectsKeysThatAreNotANoteValue)
{
    EXPECT_FALSE(parseNoteValue(""));
    EXPECT_FALSE(parseNoteValue("3"));
    EXPECT_FALSE(parseNoteValue("0"));
    EXPECT_FALSE(parseNoteValue("."));
    EXPECT_FALSE(parseNoteValue("4.4"));
    EXPECT_FALSE(parseNoteValue("4/3"));
    EXPECT_FALSE(parseNoteValue("4....."));
    EXPECT_EQ(parseNoteValue("3").error(), "3 is not a note value");
}

TEST(NoteValueInputTest, NamesTheNoteValue)
{
    EXPECT_EQ(noteValueName(*parseNoteValue("8")), "eighth");
    EXPECT_EQ(noteValueName(*parseNoteValue("4.")), "dotted quarter");
    EXPECT_EQ(noteValueName(*parseNoteValue("2..")), "double dotted half");
}
