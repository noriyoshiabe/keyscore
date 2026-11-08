#include "core/NoteValueInput.h"
#include "core/Document.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <optional>

TEST(NoteValueInputTest, ReadsTheBaseValueFromItsDenominator)
{
    EXPECT_EQ(parseNoteValue("1")->value.base, NoteValueBase::whole);
    EXPECT_EQ(parseNoteValue("4")->value.base, NoteValueBase::quarter);
    EXPECT_EQ(parseNoteValue("16")->value.base, NoteValueBase::_16th);
    EXPECT_EQ(parseNoteValue("128")->value.base, NoteValueBase::_128th);
    EXPECT_EQ(parseNoteValue("16")->value.time, Fraction(1, 16));
    EXPECT_EQ(parseNoteValue("16")->tuplet, std::nullopt);
}

TEST(NoteValueInputTest, AddsHalfOfTheValueBeforeForEachDot)
{
    auto dotted = parseNoteValue("4.");
    ASSERT_TRUE(dotted);
    EXPECT_EQ(dotted->value.dots, 1);
    EXPECT_EQ(dotted->value.time, Fraction(3, 8));

    auto doubleDotted = parseNoteValue("4..");
    ASSERT_TRUE(doubleDotted);
    EXPECT_EQ(doubleDotted->value.dots, 2);
    EXPECT_EQ(doubleDotted->value.time, Fraction(7, 16));
}

TEST(NoteValueInputTest, ReadsATupletInTheTimeOfThePowerOfTwoBelow)
{
    auto triplet = parseNoteValue("8/3");
    ASSERT_TRUE(triplet);
    EXPECT_EQ(triplet->value.time, Fraction(1, 8));
    EXPECT_EQ(triplet->tuplet, (TupletRatio{3, 2}));

    EXPECT_EQ(parseNoteValue("16/5")->tuplet, (TupletRatio{5, 4}));
    EXPECT_EQ(parseNoteValue("4./6")->tuplet, (TupletRatio{6, 4}));
    EXPECT_EQ(parseNoteValue("8/7")->tuplet, (TupletRatio{7, 4}));
    EXPECT_EQ(parseNoteValue("8/9")->tuplet, (TupletRatio{9, 8}));
}

TEST(NoteValueInputTest, RejectsKeysThatAreNotANoteValue)
{
    EXPECT_FALSE(parseNoteValue(""));
    EXPECT_FALSE(parseNoteValue("3"));
    EXPECT_FALSE(parseNoteValue("0"));
    EXPECT_FALSE(parseNoteValue("."));
    EXPECT_FALSE(parseNoteValue("4.4"));
    EXPECT_FALSE(parseNoteValue("4....."));
    EXPECT_FALSE(parseNoteValue("4/"));
    EXPECT_FALSE(parseNoteValue("4/2"));
    EXPECT_FALSE(parseNoteValue("4/4"));
    EXPECT_FALSE(parseNoteValue("4/3/3"));
    EXPECT_FALSE(parseNoteValue("/3"));
    EXPECT_EQ(parseNoteValue("3").error(), "3 is not a note value");
}

TEST(NoteValueInputTest, NamesTheNoteValue)
{
    EXPECT_EQ(noteValueName(parseNoteValue("8")->value), "eighth");
    EXPECT_EQ(noteValueName(parseNoteValue("4.")->value), "dotted quarter");
    EXPECT_EQ(noteValueName(parseNoteValue("2..")->value), "double dotted half");
    EXPECT_EQ(noteValueName(parseNoteValue("8/3")->value, TupletRatio{3, 2}), "eighth 3:2");
}
