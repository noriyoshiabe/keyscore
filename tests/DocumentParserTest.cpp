#include "TestSupport.h"

#include "core/Document.h"
#include "core/ParseWarning.h"
#include "core/Tuning.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <expected>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace {

std::expected<Document, std::string> loadExample(const std::string &name)
{
    auto path = std::string(KEYSCORE_MNX_EXAMPLES_DIR) + "/" + name + ".json";
    return test::load(path);
}

}

TEST(DocumentParserTest, ReturnsAnErrorForAValueOfTheWrongType)
{
    auto data = std::string(KEYSCORE_TEST_DATA_DIR) + "/";
    auto document = Document::fromFile(data + "octave-as-text.json");

    ASSERT_FALSE(document);
    EXPECT_NE(document.error().find("Failed to read document"), std::string::npos) << document.error();
    // The error names the place of the value.
    EXPECT_NE(document.error().find("/parts/0/measures/0/sequences/0/content/0/notes/0/pitch/octave"), std::string::npos) << document.error();
}

TEST(DocumentParserTest, ReadsAFileWithPropertiesAndContentThatItDoesNotKnow)
{
    auto data = std::string(KEYSCORE_TEST_DATA_DIR) + "/";
    auto document = Document::fromFile(data + "unknown-properties-and-content.json");
    ASSERT_TRUE(document) << document.error();

    // The schema allows no property that it does not know, so only the tests validate files.
    EXPECT_FALSE(test::validateMNX(data + "unknown-properties-and-content.json"));

    // The content that it does not know takes no time.
    auto &events = document->document.parts[0]->staffs[0]->voices[0]->events;
    ASSERT_EQ(events.size(), 2u);
    EXPECT_EQ(events.begin()->first, Fraction(0, 1));
    EXPECT_EQ(std::next(events.begin())->first, Fraction(1, 4));
    EXPECT_EQ(document->warnings, (std::vector<ParseWarning>{{ParseWarningKind::UnknownContent, 1, 1}}));
}

TEST(DocumentParserTest, WarnsAboutWhatItSkipsWithThePlace)
{
    auto data = std::string(KEYSCORE_TEST_DATA_DIR) + "/";
    auto document = Document::fromFile(data + "skipped-notation.json");
    ASSERT_TRUE(document) << document.error();

    EXPECT_EQ(document->warnings, (std::vector<ParseWarning>{
                                      {ParseWarningKind::UnknownBarline, 0, 1},
                                      {ParseWarningKind::UnknownClef, 1, 2},
                                      {ParseWarningKind::GraceNotes, 1, 2},
                                      {ParseWarningKind::SkippedTies, 1, 2},
                                  }));
    // A barline that it does not know is drawn as a regular one.
    ASSERT_EQ(document->document.barlines.size(), 1u);
    EXPECT_EQ(document->document.barlines.begin()->second->barline, BarlineType::regular);
    EXPECT_EQ(parseWarningPlace(document->warnings[1]), "part 1, measure 2");
}

TEST(DocumentParserTest, AnErrorSaysWhereItIs)
{
    auto data = std::string(KEYSCORE_TEST_DATA_DIR) + "/";
    auto document = Document::fromFile(data + "octave-out-of-range.json");

    ASSERT_FALSE(document);
    EXPECT_EQ(document.error(), "In part 1, measure 2: octave of Pitch is invalid.: 12");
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
    EXPECT_EQ(voices[0]->events.size(), 8u);
    EXPECT_TRUE(voices[1]->events.empty());
}

TEST(DocumentParserTest, StartsEverySequenceAtTheStartOfTheMeasure)
{
    auto document = loadExample("multiple-voices");
    ASSERT_TRUE(document) << document.error();

    auto &voices = document->parts[0]->staffs[0]->voices;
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
    EXPECT_EQ(events.begin()->second->duration, Fraction(3, 8));
}

TEST(DocumentParserTest, SkipsGraceNotes)
{
    auto document = loadExample("grace-note");
    ASSERT_TRUE(document) << document.error();

    auto &events = document->parts[0]->staffs[0]->voices[0]->events;
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(events.begin()->first, Fraction(0, 1));
}

TEST(DocumentParserTest, ReadsTupletsAsGroups)
{
    // In the first measure, two triplets of 2 eighths each: a quarter and an eighth, then three eighths.
    // Then two quarter notes.
    auto document = loadExample("tuplets");
    ASSERT_TRUE(document) << document.error();

    auto &voice = *document->parts[0]->staffs[0]->voices[0];
    std::vector<std::pair<Fraction, Fraction>> events;
    for (auto &[time, event] : voice.events) {
        if (time < Fraction(1, 1)) {
            events.push_back({time, event->duration});
        }
    }
    EXPECT_EQ(events, (std::vector<std::pair<Fraction, Fraction>>{
                          {{0, 1}, {1, 6}}, {{1, 6}, {1, 12}}, {{1, 4}, {1, 12}}, {{1, 3}, {1, 12}}, {{5, 12}, {1, 12}}, {{1, 2}, {1, 4}}, {{3, 4}, {1, 4}}}));

    ASSERT_LE(2u, voice.tuplets.size());
    auto &second = *std::next(voice.tuplets.begin())->second;
    EXPECT_EQ(second.time, Fraction(1, 4));
    EXPECT_EQ(second.duration, Fraction(1, 4));
    EXPECT_EQ(second.actual, 3);
    EXPECT_EQ(second.normal, 2);
    EXPECT_EQ(second.parent.lock().get(), &voice);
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
    ASSERT_FALSE(voices[1]->events.empty());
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

TEST(DocumentParserTest, JoinsTiedNotesIntoOneEvent)
{
    auto document = loadExample("ties");
    ASSERT_TRUE(document) << document.error();

    // C, E tied to E, and C tied over the barline to two half notes.
    std::vector<std::pair<Fraction, Fraction>> spans;
    for (auto &[time, event] : document->parts[0]->staffs[0]->voices[0]->events) {
        spans.push_back({time, event->duration});
        EXPECT_FALSE(event->as<NoteEvent>().notes[0]->tied);
    }
    EXPECT_EQ(spans, (std::vector<std::pair<Fraction, Fraction>>{{{0, 1}, {1, 4}}, {{1, 4}, {1, 2}}, {{3, 4}, {5, 4}}}));
}

TEST(DocumentParserTest, SkipsTiesThatCannotBeStored)
{
    auto document = loadExample("tie-target-type");
    ASSERT_TRUE(document) << document.error();

    // The ties to another voice, to a note past the next event, over a jump and let ring are skipped.
    // The tie over the barline joins its notes into one event.
    // The tie from the last note of an arpeggio to a chord of other notes is kept.
    std::vector<Pitch> tiedPitches;
    for (auto &voice : document->parts[0]->staffs[0]->voices) {
        for (auto &[_, event] : voice->events) {
            for (auto &note : event->as<NoteEvent>().notes) {
                if (note->tied) {
                    tiedPitches.push_back(note->pitch);
                }
            }
        }
    }
    EXPECT_EQ(tiedPitches, (std::vector<Pitch>{{0, 5, NoteStep::C}}));
}

TEST(DocumentParserTest, ReadsSlurs)
{
    auto document = loadExample("slurs");
    ASSERT_TRUE(document) << document.error();

    auto &voice = *document->parts[0]->staffs[0]->voices[0];
    ASSERT_EQ(voice.slurs.size(), 2u);
    auto eventAt = [&](Fraction time) { return voice.events.find(time)->second->id; };
    EXPECT_EQ(voice.slurs[0]->start, eventAt(Fraction(0, 1)));
    EXPECT_EQ(voice.slurs[0]->end, eventAt(Fraction(3, 4)));
    EXPECT_EQ(voice.slurs[1]->start, eventAt(Fraction(1, 1)));
    EXPECT_EQ(voice.slurs[1]->end, eventAt(Fraction(7, 4)));
}

TEST(DocumentParserTest, ReadsTheSlursOfTheNotesOfAChordAsOne)
{
    auto document = loadExample("slurs-targeting-specific-notes");
    ASSERT_TRUE(document) << document.error();

    EXPECT_EQ(document->parts[0]->staffs[0]->voices[0]->slurs.size(), 1u);
}

TEST(DocumentParserTest, ReadsTablatureInWrittenPitch)
{
    auto data = std::string(KEYSCORE_TEST_DATA_DIR) + "/";
    auto document = test::load(data + "guitar-tablature.json");
    ASSERT_TRUE(document) << document.error();

    auto &part = document->parts[0];
    EXPECT_EQ(part->octaveTransposition, -1);
    EXPECT_EQ(part->tuning, GuitarTuning.tuning);
    EXPECT_EQ(part->staffs[0]->notation, StaffNotation::Both);

    auto &events = part->staffs[0]->voices[0]->events;
    ASSERT_EQ(events.size(), 5u);
    auto note = [&](int index) { return std::next(events.begin(), index)->second->as<NoteEvent>().notes[0]; };
    EXPECT_EQ(note(0)->pitch, (Pitch{0, 4, NoteStep::C}));
    EXPECT_EQ(note(0)->tab, (TabPosition{5, 3}));
    // Its fret is left out in the file.
    EXPECT_EQ(note(3)->pitch, (Pitch{0, 4, NoteStep::G}));
    EXPECT_EQ(note(3)->tab, (TabPosition{3, 0}));
}

// The tablature example of MNX writes the notes an octave above the strings.
// Keyscore keeps the frets of the file, and does not check them against the pitches.
TEST(DocumentParserTest, KeepsTheFretsOfTheFile)
{
    auto document = loadExample("tablature");
    ASSERT_TRUE(document) << document.error();

    auto &part = document->parts[0];
    EXPECT_EQ(part->octaveTransposition, 0);
    EXPECT_EQ(part->tuning.size(), 6u);
    auto &noteEvent = part->staffs[0]->voices[0]->events.begin()->second->as<NoteEvent>();
    EXPECT_EQ(noteEvent.notes[0]->pitch, (Pitch{0, 4, NoteStep::C}));
    EXPECT_EQ(noteEvent.notes[0]->tab, (TabPosition{5, 3}));
}

TEST(DocumentParserTest, SkipsTranspositionsThatAreNotOctaves)
{
    auto document = loadExample("keyfifths-flip");
    ASSERT_TRUE(document) << document.error();

    for (auto &part : document->parts) {
        EXPECT_EQ(part->octaveTransposition, 0);
    }
}
