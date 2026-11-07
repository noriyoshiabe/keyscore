#include "TestSupport.h"

#include "core/Document.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <expected>
#include <iterator>
#include <string>

namespace {

std::expected<Document, std::string> loadExample(const std::string &name)
{
    auto path = std::string(KEYSCORE_MNX_EXAMPLES_DIR) + "/" + name + ".json";
    return Document::fromFile(path, test::resourcePath("mnx-schema.json"));
}

}

TEST(DocumentParserTest, ReturnsAnErrorForAValueOfTheWrongType)
{
    auto data = std::string(KEYSCORE_TEST_DATA_DIR) + "/";
    auto document = Document::fromFile(data + "octave-as-text.json", data + "accept-anything.schema.json");

    ASSERT_FALSE(document);
    EXPECT_NE(document.error().find("Failed to read document"), std::string::npos) << document.error();
}

TEST(DocumentParserTest, ReadsKeySignatures)
{
    auto document = loadExample("key-signatures");
    ASSERT_TRUE(document) << document.error();

    auto &keySignatures = document->keySignatures;
    ASSERT_EQ(keySignatures.size(), 2u);
    EXPECT_EQ(keySignatures.at(Fraction(0, 1))->fifths, 4);
    EXPECT_EQ(keySignatures.at(Fraction(2, 1))->fifths, -4);
}

TEST(DocumentParserTest, KeepsOneVoiceAcrossMeasures)
{
    auto document = loadExample("two-bar-c-major-scale");
    ASSERT_TRUE(document) << document.error();

    auto &voices = document->parts[0]->staffs[0]->voices;
    ASSERT_EQ(voices.size(), 1u);
    EXPECT_EQ(voices[0]->events.size(), 8u);
}

TEST(DocumentParserTest, StartsEverySequenceAtTheStartOfTheMeasure)
{
    auto document = loadExample("multiple-voices");
    ASSERT_TRUE(document) << document.error();

    auto &voices = document->parts[0]->staffs[0]->voices;
    ASSERT_EQ(voices.size(), 2u);
    EXPECT_EQ(voices[0]->events.begin()->first, Fraction(0, 1));
    EXPECT_EQ(voices[1]->events.begin()->first, Fraction(0, 1));
    EXPECT_EQ(voices[0]->events.upper_bound(Fraction(1, 2))->first, Fraction(1, 1));
    EXPECT_EQ(document->measureCount(), 2);
}

TEST(DocumentParserTest, ReadsDots)
{
    auto document = loadExample("dotted-notes");
    ASSERT_TRUE(document) << document.error();

    auto &events = document->parts[0]->staffs[0]->voices[0]->events;
    auto &first = events.begin()->second->duration;
    EXPECT_EQ(first.dots, 1);
    EXPECT_EQ(first.time, Fraction(3, 8));
}

TEST(DocumentParserTest, SkipsGraceNotes)
{
    auto document = loadExample("grace-note");
    ASSERT_TRUE(document) << document.error();

    auto &events = document->parts[0]->staffs[0]->voices[0]->events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events.begin()->first, Fraction(0, 1));
}

TEST(DocumentParserTest, SkipsTupletsAndKeepsTheirTime)
{
    // Two tuplets of 2 eighths each, then two quarter notes.
    auto document = loadExample("tuplets");
    ASSERT_TRUE(document) << document.error();

    auto &events = document->parts[0]->staffs[0]->voices[0]->events;
    ASSERT_EQ(events.size(), 2u);
    EXPECT_EQ(events.begin()->first, Fraction(1, 2));
    EXPECT_EQ(std::next(events.begin())->first, Fraction(3, 4));
}

TEST(DocumentParserTest, SkipsTremolosAndKeepsTheirTime)
{
    auto document = loadExample("multi-note-tremolos");
    ASSERT_TRUE(document) << document.error();

    EXPECT_TRUE(document->parts[0]->staffs[0]->voices[0]->events.empty());
}

TEST(DocumentParserTest, SkipsSpacesAndKeepsTheirTime)
{
    // The second voice starts with a space of 1/4.
    auto document = loadExample("tie-target-type");
    ASSERT_TRUE(document) << document.error();

    auto &voices = document->parts[0]->staffs[0]->voices;
    ASSERT_EQ(voices.size(), 2u);
    EXPECT_EQ(voices[1]->events.begin()->first, Fraction(1, 4));
}

TEST(DocumentParserTest, ReadsTheClefPositionInAMeasure)
{
    auto document = loadExample("clef-changes");
    ASSERT_TRUE(document) << document.error();

    auto &clefEvents = document->parts[0]->staffs[0]->clefEvents;
    ASSERT_EQ(clefEvents.size(), 2u);
    EXPECT_EQ(clefEvents.at(Fraction(0, 1))->sign, ClefSign::G);
    EXPECT_EQ(clefEvents.at(Fraction(1, 2))->sign, ClefSign::F);
}
