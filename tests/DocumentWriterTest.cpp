#include "core/DocumentWriter.h"
#include "TestSupport.h"

#include "core/Document.h"
#include "core/MNX.h"
#include "core/Tuning.h"
#include "core/Type.h"

#include <QTemporaryDir>
#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <initializer_list>
#include <memory>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

#ifdef __APPLE__
#include <sys/types.h>
#include <sys/xattr.h>
#include <utility>
#endif

namespace {

const NoteValue Quarter = {{1, 4}, NoteValueBase::quarter, 0};
const NoteValue Half = {{1, 2}, NoteValueBase::half, 0};

std::shared_ptr<NoteEvent> insertChord(Document &document, std::shared_ptr<Voice> voice, Fraction time, NoteValue duration, std::initializer_list<Pitch> pitches)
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
    return noteEvent;
}

MNX write(const Document &document)
{
    auto mnx = DocumentWriter::write(document);
    if (!mnx) {
        ADD_FAILURE() << mnx.error();
        return {};
    }
    return *mnx;
}

const MNX::Event &eventAt(const MNX::Sequence &sequence, size_t index)
{
    return std::get<MNX::Event>(sequence.content.at(index));
}

}

TEST(DocumentWriterTest, WritesChordsAndTheRestsThatFillGaps)
{
    auto document = Document::newDocument();
    auto voice = document.parts[0]->staffs[0]->voices[0];
    insertChord(document, voice, {0, 1}, Quarter, {{0, 4, NoteStep::C}, {1, 4, NoteStep::F}});

    auto mnx = write(document);
    auto &sequences = mnx.parts.at(0).measures.at(0).sequences;
    ASSERT_EQ(sequences.size(), 1u);

    auto &chord = eventAt(sequences[0], 0);
    EXPECT_EQ(chord.duration.base, "quarter");
    ASSERT_EQ(chord.notes->size(), 2u);
    EXPECT_EQ(chord.notes->at(0).pitch.step, "C");
    EXPECT_FALSE(chord.notes->at(0).pitch.alter);
    EXPECT_EQ(chord.notes->at(1).pitch.alter, 1);

    // A quarter rest and a half rest fill the rest of the measure, as the layout draws them.
    ASSERT_EQ(sequences[0].content.size(), 3u);
    EXPECT_TRUE(eventAt(sequences[0], 1).rest);
    EXPECT_EQ(eventAt(sequences[0], 1).duration.base, "quarter");
    EXPECT_EQ(eventAt(sequences[0], 2).duration.base, "half");
}

TEST(DocumentWriterTest, WritesAnEmptyMeasureAsAFullMeasureRest)
{
    auto document = Document::newDocument();
    auto voice = document.parts[0]->staffs[0]->voices[0];
    insertChord(document, voice, {1, 1}, Quarter, {{0, 4, NoteStep::C}});

    auto mnx = write(document);
    auto &sequence = mnx.parts.at(0).measures.at(0).sequences.at(0);
    EXPECT_TRUE(sequence.fullMeasure);
    EXPECT_TRUE(sequence.content.empty());
}

TEST(DocumentWriterTest, SplitsANoteOverABarlineWithATie)
{
    auto document = Document::newDocument();
    auto voice = document.parts[0]->staffs[0]->voices[0];
    insertChord(document, voice, {3, 4}, Half, {{0, 4, NoteStep::C}});

    auto mnx = write(document);
    auto &measures = mnx.parts.at(0).measures;
    // After a half rest and a quarter rest.
    auto &first = eventAt(measures.at(0).sequences.at(0), 2);
    auto &second = eventAt(measures.at(1).sequences.at(0), 0);
    EXPECT_EQ(first.duration.base, "quarter");
    EXPECT_EQ(second.duration.base, "quarter");
    ASSERT_TRUE(first.notes->at(0).ties);
    EXPECT_EQ(first.notes->at(0).ties->at(0).target, second.notes->at(0).id);
}

TEST(DocumentWriterTest, WritesTiesAndSlursOfTheDocument)
{
    auto document = Document::newDocument();
    auto voice = document.parts[0]->staffs[0]->voices[0];
    auto first = insertChord(document, voice, {0, 1}, Quarter, {{0, 4, NoteStep::C}, {0, 4, NoteStep::E}});
    insertChord(document, voice, {1, 4}, Quarter, {{0, 4, NoteStep::C}, {0, 4, NoteStep::G}});
    auto last = insertChord(document, voice, {1, 2}, Quarter, {{0, 4, NoteStep::D}});
    // E has no E to reach in the next chord.
    document.setTied(first->notes[0], true);
    document.setTied(first->notes[1], true);
    document.addSlur(voice, std::make_shared<Slur>(ID::generate(), first->id, last->id));

    auto mnx = write(document);
    auto &sequence = mnx.parts.at(0).measures.at(0).sequences.at(0);
    auto &start = eventAt(sequence, 0);
    EXPECT_EQ(start.notes->at(0).ties->at(0).target, eventAt(sequence, 1).notes->at(0).id);
    EXPECT_FALSE(start.notes->at(1).ties);
    ASSERT_TRUE(start.slurs);
    EXPECT_EQ(start.slurs->at(0).target, eventAt(sequence, 2).id);
}

TEST(DocumentWriterTest, WritesEmptySequencesForTheVoicesBefore)
{
    auto document = Document::newDocument();
    auto voices = document.parts[0]->staffs[0]->voices;
    insertChord(document, voices[2], {0, 1}, {{1, 1}, NoteValueBase::whole, 0}, {{0, 5, NoteStep::C}});

    auto mnx = write(document);
    auto &sequences = mnx.parts.at(0).measures.at(0).sequences;
    ASSERT_EQ(sequences.size(), 3u);
    EXPECT_TRUE(sequences[0].fullMeasure);
    EXPECT_TRUE(sequences[1].content.empty());
    EXPECT_FALSE(sequences[1].fullMeasure);
    EXPECT_EQ(eventAt(sequences[2], 0).notes->at(0).pitch.step, "C");
}

TEST(DocumentWriterTest, WritesATupletOverABarlineAsOneInEachMeasure)
{
    auto document = Document::newDocument();
    auto voice = document.parts[0]->staffs[0]->voices[0];
    // A triplet of quarters over the barline: the second quarter is cut in the middle.
    document.addTuplet(voice, std::make_shared<TupletGroup>(ID::generate(), Fraction(3, 4), Fraction(1, 2), 3, 2));
    for (int i = 0; i < 3; ++i) {
        insertChord(document, voice, Fraction(3, 4) + Fraction(i, 6), {{1, 6}, NoteValueBase::quarter, 0}, {{0, 4, NoteStep::C}});
    }

    auto mnx = write(document);
    for (auto measureIndex : {0, 1}) {
        auto &content = mnx.parts.at(0).measures.at(measureIndex).sequences.at(0).content;
        // In the first measure after a half rest and a quarter rest.
        auto &tuplet = std::get<MNX::Tuplet>(content.at(measureIndex == 0 ? 2 : 0));
        // Each half holds a quarter and an eighth of the triplet: 3 eighths in the time of 2.
        EXPECT_EQ(tuplet.inner.duration.base, "eighth");
        EXPECT_EQ(tuplet.inner.multiple, 3);
        EXPECT_EQ(tuplet.outer.multiple, 2);
        EXPECT_EQ(tuplet.content.size(), 2u);
    }
}

TEST(DocumentWriterTest, WritesTheGlobalMeasuresAndClefs)
{
    auto document = Document::newDocument();
    auto staff = document.parts[0]->staffs[0];
    insertChord(document, staff->voices[0], {0, 1}, {{2, 1}, NoteValueBase::breve, 0}, {{0, 4, NoteStep::C}});
    document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(1, 1), static_cast<int16_t>(-2)));
    document.setBarline(std::make_shared<Barline>(ID::generate(), Fraction(1, 1), BarlineType::final));
    document.setClef(staff, std::make_shared<ClefEvent>(ID::generate(), Fraction(3, 2), ClefSign::F, 2));

    auto mnx = write(document);
    auto &measures = mnx.global.measures;
    ASSERT_EQ(measures.size(), 2u);
    EXPECT_EQ(measures[0].time->count, 4);
    EXPECT_FALSE(measures[1].time);
    EXPECT_EQ(measures[1].key->fifths, -2);
    EXPECT_EQ(measures[1].barline->type, "final");

    auto &clefs = *mnx.parts.at(0).measures.at(1).clefs;
    EXPECT_EQ(clefs.at(0).clef.sign, "F");
    EXPECT_EQ(clefs.at(0).position->fraction, (std::array<int64_t, 2>{1, 2}));
}

TEST(DocumentWriterTest, KeepsTheEmptyMeasuresAtTheEnd)
{
    auto document = Document::newDocument();
    insertChord(document, document.parts[0]->staffs[0]->voices[0], {0, 1}, Quarter, {{0, 4, NoteStep::C}});
    document.setMinimumMeasureCount(3);

    EXPECT_EQ(write(document).global.measures.size(), 3u);
    auto reloaded = test::reloaded(document);
    ASSERT_TRUE(reloaded) << reloaded.error();
    EXPECT_EQ(reloaded->measureCount(), 3);
}

TEST(DocumentWriterTest, SaveThroughALinkReplacesTheFileItPointsTo)
{
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    std::filesystem::path real = dir.filePath("real.json").toStdString();
    std::filesystem::path link = dir.filePath("link.json").toStdString();
    ASSERT_TRUE(Document::newDocument().save(real));
    std::error_code error;
    std::filesystem::create_symlink(real, link, error);
    if (error) {
        GTEST_SKIP() << "Cannot make a link: " << error.message();
    }

    auto document = Document::newDocument();
    insertChord(document, document.parts[0]->staffs[0]->voices[0], {0, 1}, Quarter, {{0, 4, NoteStep::C}});
    ASSERT_TRUE(document.save(link));

    EXPECT_TRUE(std::filesystem::is_symlink(link));
    auto saved = test::load(real);
    ASSERT_TRUE(saved) << saved.error();
    EXPECT_EQ(saved->parts[0]->staffs[0]->voices[0]->events.size(), 1u);
}

TEST(DocumentWriterTest, SaveKeepsThePermissionsOfTheFile)
{
#ifdef _WIN32
    GTEST_SKIP() << "Windows keeps only whether a file is read-only.";
#endif
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    std::filesystem::path path = dir.filePath("score.json").toStdString();
    ASSERT_TRUE(Document::newDocument().save(path));
    auto permissions = std::filesystem::perms::owner_read | std::filesystem::perms::owner_write;
    std::filesystem::permissions(path, permissions);

    ASSERT_TRUE(Document::newDocument().save(path));

    EXPECT_EQ(std::filesystem::status(path).permissions() & std::filesystem::perms::all, permissions);
}

TEST(DocumentWriterTest, SaveWritesAFileWithHardLinksInPlace)
{
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    std::filesystem::path path = dir.filePath("score.json").toStdString();
    std::filesystem::path other = dir.filePath("other.json").toStdString();
    ASSERT_TRUE(Document::newDocument().save(path));
    std::error_code error;
    std::filesystem::create_hard_link(path, other, error);
    if (error) {
        GTEST_SKIP() << "Cannot make a hard link: " << error.message();
    }

    auto document = Document::newDocument();
    insertChord(document, document.parts[0]->staffs[0]->voices[0], {0, 1}, Quarter, {{0, 4, NoteStep::C}});
    ASSERT_TRUE(document.save(path));

    EXPECT_EQ(std::filesystem::hard_link_count(path), 2u);
    auto saved = test::load(other);
    ASSERT_TRUE(saved) << saved.error();
    EXPECT_EQ(saved->parts[0]->staffs[0]->voices[0]->events.size(), 1u);
}

#ifdef __APPLE__
TEST(DocumentWriterTest, SaveKeepsTheExtendedAttributesOfTheFile)
{
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    std::filesystem::path path = dir.filePath("score.json").toStdString();
    ASSERT_TRUE(Document::newDocument().save(path));
    std::string value = "keyscore";
    ASSERT_EQ(setxattr(path.c_str(), "com.keyscore.test", value.data(), value.size(), 0, 0), 0);

    ASSERT_TRUE(Document::newDocument().save(path));

    std::string read(value.size(), '\0');
    EXPECT_TRUE(std::cmp_equal(getxattr(path.c_str(), "com.keyscore.test", read.data(), read.size(), 0, 0), value.size()));
    EXPECT_EQ(read, value);
}
#endif

TEST(DocumentWriterTest, WritesTablatureInSoundingPitch)
{
    auto document = Document::newDocument();
    auto part = document.parts[0];
    document.setTuning(part, GuitarTuning.tuning);
    document.setOctaveTransposition(part, GuitarTuning.octaveTransposition);
    document.setNotation(part->staffs[0], StaffNotation::Tab);
    auto noteEvent = insertChord(document, part->staffs[0]->voices[0], Fraction::zero(), Quarter, {{0, 4, NoteStep::C}});
    noteEvent->notes[0]->tab = TabPosition{5, 3};

    auto mnx = write(document);
    ASSERT_EQ(mnx.parts.size(), 1u);
    auto &mnxPart = mnx.parts[0];
    ASSERT_TRUE(mnxPart.transposition);
    EXPECT_EQ(mnxPart.transposition->interval.halfSteps, 12);
    EXPECT_EQ(mnxPart.transposition->interval.staffDistance, 7);
    EXPECT_EQ(mnxPart.staffNotations, (std::vector<std::string>{"tab"}));

    auto &stringConfigs = mnxPart.measures[0].stringConfigs;
    ASSERT_TRUE(stringConfigs);
    ASSERT_EQ(stringConfigs->size(), 1u);
    auto &strings = stringConfigs->at(0).config.strings;
    ASSERT_EQ(strings.size(), 6u);
    EXPECT_EQ(strings[0].step, "E");
    EXPECT_EQ(strings[0].octave, 4);
    EXPECT_EQ(strings[5].octave, 2);

    auto &mnxNote = eventAt(mnxPart.measures[0].sequences[0], 0).notes->at(0);
    EXPECT_EQ(mnxNote.pitch.octave, 3);
    ASSERT_TRUE(mnxNote.tab);
    EXPECT_EQ(mnxNote.tab->string, 5);
    EXPECT_EQ(mnxNote.tab->fret, 3);
}

TEST(DocumentWriterTest, LeavesOutTheNotationOfStandardStaves)
{
    auto document = Document::newDocument();

    auto mnx = write(document);
    ASSERT_EQ(mnx.parts.size(), 1u);
    EXPECT_FALSE(mnx.parts[0].staffNotations);
    EXPECT_FALSE(mnx.parts[0].transposition);
    EXPECT_FALSE(mnx.parts[0].measures[0].stringConfigs);
}

TEST(DocumentWriterTest, TablatureReadsBack)
{
    auto data = std::string(KEYSCORE_TEST_DATA_DIR) + "/";
    auto document = test::load(data + "guitar-tablature.json");
    ASSERT_TRUE(document) << document.error();

    auto reloaded = test::reloaded(*document);
    ASSERT_TRUE(reloaded) << reloaded.error();
    EXPECT_EQ(test::describe(*reloaded), test::describe(*document));
    EXPECT_EQ(test::mnx(*reloaded), test::mnx(*document));
}

TEST(DocumentWriterTest, NamesOfPartsReadBack)
{
    auto document = Document::newDocument();
    EXPECT_FALSE(write(document).parts[0].name);
    EXPECT_FALSE(write(document).parts[0].shortName);

    document.setPartName(document.parts[0], "Guitar", "Gt.");
    auto reloaded = test::reloaded(document);
    ASSERT_TRUE(reloaded) << reloaded.error();
    EXPECT_EQ(reloaded->parts[0]->name, "Guitar");
    EXPECT_EQ(reloaded->parts[0]->shortName, "Gt.");
}
