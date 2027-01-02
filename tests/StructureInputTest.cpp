#include "core/StructureInput.h"
#include "core/Document.h"

#include <gtest/gtest.h>

TEST(StructureInputTest, ReadsATimeSignature)
{
    auto timeSignature = parseTimeSignature("6/8");
    ASSERT_TRUE(timeSignature);
    EXPECT_EQ(timeSignature->count, 6);
    EXPECT_EQ(timeSignature->unit, 8);
    EXPECT_EQ(parseTimeSignature("12/16")->count, 12);
}

TEST(StructureInputTest, RefusesATimeSignatureOutOfRange)
{
    for (auto keys : {"", "3", "3/", "/4", "0/4", "100/4", "3/3", "3/128", "3/4/4"}) {
        EXPECT_FALSE(parseTimeSignature(keys)) << keys;
    }
    EXPECT_EQ(parseTimeSignature("3/3").error(), "3/3 is not a time signature");
}

TEST(StructureInputTest, ReadsAKeyByTheNameOfItsMajorKey)
{
    EXPECT_EQ(parseKeySignature("C"), 0);
    EXPECT_EQ(parseKeySignature("0C"), 0);
    EXPECT_EQ(parseKeySignature("G"), 1);
    EXPECT_EQ(parseKeySignature("B"), 5);
    EXPECT_EQ(parseKeySignature("F"), -1);
    EXPECT_EQ(parseKeySignature("-E"), -3);
    EXPECT_EQ(parseKeySignature("^F"), 6);
    EXPECT_EQ(parseKeySignature("^C"), 7);
    EXPECT_EQ(parseKeySignature("-C"), -7);
}

TEST(StructureInputTest, RefusesAKeyWithMoreThanSevenAccidentals)
{
    for (auto keys : {"", "H", "^G", "-F", "--B", "^^C", "C^", "CC"}) {
        EXPECT_FALSE(parseKeySignature(keys)) << keys;
    }
}

TEST(StructureInputTest, ReadsAClefOnItsUsualLineOrOnAGivenOne)
{
    EXPECT_EQ(parseClef("G")->sign, ClefSign::G);
    EXPECT_EQ(parseClef("G")->staffPosition, -2);
    EXPECT_EQ(parseClef("F")->staffPosition, 2);
    EXPECT_EQ(parseClef("C")->staffPosition, 0);
    EXPECT_EQ(parseClef("C4")->staffPosition, 2);
    EXPECT_EQ(parseClef("C1")->staffPosition, -4);
    EXPECT_EQ(parseClef("P")->sign, ClefSign::P);
    EXPECT_EQ(parseClef("P")->staffPosition, 0);

    for (auto keys : {"", "A", "C0", "C6", "C44", "4"}) {
        EXPECT_FALSE(parseClef(keys)) << keys;
    }
}

TEST(StructureInputTest, ReadsABarlineByItsLetter)
{
    EXPECT_EQ(parseBarline("R"), BarlineType::regular);
    EXPECT_EQ(parseBarline("D"), BarlineType::_double);
    EXPECT_EQ(parseBarline("F"), BarlineType::final);
    EXPECT_FALSE(parseBarline("DD"));
    EXPECT_FALSE(parseBarline(""));
}

TEST(StructureInputTest, ReadsAnInstrumentByItsLetters)
{
    EXPECT_EQ(parseInstrument("G")->name, "Guitar");
    EXPECT_EQ(parseInstrument("GD")->tuning.name, "Guitar, drop D");
    EXPECT_EQ(parseInstrument("B")->tuning.tuning.size(), 4u);
    EXPECT_EQ(parseInstrument("B5")->tuning.tuning.size(), 5u);
    EXPECT_EQ(parseInstrument("V")->clefs.size(), 1u);
    EXPECT_EQ(parseInstrument("K")->clefs.size(), 2u);
    for (auto keys : {"", "-", "D", "G5", "VV"}) {
        EXPECT_FALSE(parseInstrument(keys)) << keys;
    }
}

TEST(StructureInputTest, ReadsANotationByItsLetter)
{
    EXPECT_EQ(parseNotation("S"), StaffNotation::Standard);
    EXPECT_EQ(parseNotation("T"), StaffNotation::Tab);
    EXPECT_EQ(parseNotation("B"), StaffNotation::Both);
    EXPECT_FALSE(parseNotation(""));
    EXPECT_FALSE(parseNotation("TS"));
}
