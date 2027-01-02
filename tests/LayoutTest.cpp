#include "TestSupport.h"

#include "core/Beam.h"
#include "core/Document.h"
#include "core/Layout.h"
#include "core/LayoutContext.h"
#include "core/LayoutInflater.h"
#include "core/Tuning.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <optional>
#include <ranges>
#include <utility>
#include <vector>

namespace {

constexpr float PageWidth = 80;

PageFormat pageFormat(float width, float height = 1000)
{
    return {{width, height}, 2};
}

void insertNote(Document &document, Fraction time, NoteValue duration, std::shared_ptr<Voice> voice = nullptr)
{
    auto noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = time;
    noteEvent->duration = duration.time;

    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    note->pitch = {0, 5, NoteStep::C};
    noteEvent->notes.push_back(note);

    document.insertEvent(voice ? voice : document.parts[0]->staffs[0]->voices[0], noteEvent);
}

// Twelve measures of quarter notes in 4/4. With `halfAt`, a half note starts there instead of two quarter notes.
Document quarterNotes(std::optional<Fraction> halfAt = std::nullopt)
{
    auto document = Document::newDocument();
    for (int i = 0; i < 12 * 4; ++i) {
        Fraction time(i, 4);
        if (halfAt && time == *halfAt + Fraction(1, 4)) {
            continue;
        }
        if (halfAt && time == *halfAt) {
            insertNote(document, time, {{1, 2}, NoteValueBase::half, 0});
        }
        else {
            insertNote(document, time, {{1, 4}, NoteValueBase::quarter, 0});
        }
    }
    document.notify();
    return document;
}

std::shared_ptr<Layout> inflate(Document document, const PageFormat &format)
{
    LayoutInflater inflater;
    inflater.ctx = std::make_shared<LayoutContext>(std::make_shared<const Document>(std::move(document)), test::font(), test::textFont());
    return inflater.inflate(format);
}

std::vector<std::shared_ptr<SystemLayout>> systemsOf(Document document)
{
    auto layout = inflate(std::move(document), pageFormat(PageWidth));

    std::vector<std::shared_ptr<SystemLayout>> systems;
    for (auto &page : layout->children) {
        for (auto &system : page->children) {
            systems.push_back(std::static_pointer_cast<SystemLayout>(system));
        }
    }
    return systems;
}

// The distances between the notes of voice 1 in the first measure, from notehead to notehead.
std::vector<float> noteDistances(Document document)
{
    auto systems = systemsOf(std::move(document));
    std::vector<float> positions;
    for (auto &element : systems[0]->children[1]->children[0]->children) {
        if (element->is<NoteEventLayout>() && element->as<NoteEventLayout>().voiceIndex == 0) {
            positions.push_back(element->as<NoteEventLayout>().origin().x);
        }
    }
    std::vector<float> distances;
    for (std::size_t i = 1; i < positions.size(); ++i) {
        distances.push_back(positions[i] - positions[i - 1]);
    }
    return distances;
}

// Lays out one document again and again with the same inflater, as the window does.
struct Relayout {
    std::shared_ptr<Document> document;
    LayoutInflater inflater;

    explicit Relayout(Document source)
        : document(std::make_shared<Document>(std::move(source)))
    {
        inflater.ctx = std::make_shared<LayoutContext>(document, test::font(), test::textFont());
    }

    // The headers and the measures of all systems.
    std::vector<std::shared_ptr<Layout>> columns(float pageWidth = PageWidth)
    {
        auto layout = inflater.inflate(pageFormat(pageWidth));

        std::vector<std::shared_ptr<Layout>> columns;
        for (auto &page : layout->children) {
            for (auto &system : page->children) {
                std::ranges::copy(system->children, std::back_inserter(columns));
            }
        }
        return columns;
    }

    // The number of the first measure of each line.
    std::vector<int> lineStarts(float pageWidth = PageWidth)
    {
        auto layout = inflater.inflate(pageFormat(pageWidth));

        std::vector<int> starts;
        for (auto &page : layout->children) {
            for (auto &system : page->children) {
                starts.push_back(system->children[1]->as<MeasureLayout>().measureNumber);
            }
        }
        return starts;
    }

    std::vector<std::shared_ptr<Layout>> measures(float pageWidth = PageWidth)
    {
        auto measures = columns(pageWidth);
        std::erase_if(measures, [](auto &layout) { return !layout->template is<MeasureLayout>(); });
        return measures;
    }
};

// Whole notes in the measures `numbers`.
Document wholeNotes(std::vector<int> numbers)
{
    auto document = Document::newDocument();
    for (auto number : numbers) {
        insertNote(document, Fraction(number - 1, 1), {{1, 1}, NoteValueBase::whole, 0});
    }
    document.notify();
    return document;
}

int firstMeasureOf(const SystemLayout &system)
{
    return system.children[1]->as<MeasureLayout>().measureNumber;
}

}

TEST(LayoutTest, BreaksLinesInOrder)
{
    auto systems = systemsOf(quarterNotes());
    ASSERT_GE(systems.size(), 2u);

    std::vector<int> measureNumbers;
    for (auto &system : systems) {
        EXPECT_TRUE(system->children[0]->is<SystemHeaderLayout>());
        for (auto &child : system->children | std::views::drop(1)) {
            measureNumbers.push_back(child->as<MeasureLayout>().measureNumber);
        }
    }
    EXPECT_EQ(measureNumbers, (std::vector<int>{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}));
}

TEST(LayoutTest, StretchesEveryLineButTheLastToThePageWidth)
{
    auto systems = systemsOf(quarterNotes());
    ASSERT_GE(systems.size(), 2u);

    // The page has the same margin on both sides.
    for (auto &system : systems | std::views::take(systems.size() - 1)) {
        EXPECT_NEAR(system->position.x + system->right(), PageWidth - system->position.x, 0.001);
    }
    EXPECT_LT(systems.back()->position.x + systems.back()->right(), PageWidth - systems.back()->position.x);
}

TEST(LayoutTest, SplitsATieAtALineBreak)
{
    auto secondLine = firstMeasureOf(*systemsOf(quarterNotes())[1]);

    // A half note on the last beat before the line break, which a tie carries over to the next line.
    // It has the same spacing as the two quarter notes it replaces, so the lines break at the same place.
    Fraction lastBeat(secondLine - 1, 1);
    lastBeat -= Fraction(1, 4);
    auto systems = systemsOf(quarterNotes(lastBeat));
    ASSERT_EQ(firstMeasureOf(*systems[1]), secondLine);

    ASSERT_EQ(systems[0]->ties.size(), 1u);
    ASSERT_EQ(systems[1]->ties.size(), 1u);

    auto &first = systems[0]->ties[0];
    EXPECT_FLOAT_EQ(first.end.x, systems[0]->right());
    EXPECT_FLOAT_EQ(first.end.y, first.start.y);

    auto &second = systems[1]->ties[0];
    EXPECT_FLOAT_EQ(second.start.x, systems[1]->headerRight());
    EXPECT_FLOAT_EQ(second.start.y, second.end.y);
    EXPECT_LT(second.start.x, second.end.x);
}

TEST(LayoutTest, StacksLinesOnPages)
{
    constexpr float PageHeight = 25;
    auto layout = inflate(quarterNotes(), pageFormat(PageWidth, PageHeight));
    ASSERT_GE(layout->children.size(), 2u);

    std::vector<int> firstMeasures;
    for (auto &page : layout->children) {
        ASSERT_TRUE(page->is<PageLayout>());
        EXPECT_FALSE(page->children.empty());
        for (auto &system : page->children) {
            EXPECT_GE(system->position.y + system->bBox.SW.y, 0);
            EXPECT_LE(system->position.y + system->bBox.NE.y, PageHeight);
            firstMeasures.push_back(firstMeasureOf(system->as<SystemLayout>()));
        }
    }
    EXPECT_EQ(firstMeasures, (std::vector<int>{1, 4, 7, 10}));

    // The pages stand one under the other, and the bounds of the layout cover them all.
    EXPECT_LT(layout->children[1]->position.y + PageHeight, layout->children[0]->position.y);
    auto &lastPage = *layout->children.back();
    EXPECT_FLOAT_EQ(layout->bBox.NE.y, PageHeight);
    EXPECT_FLOAT_EQ(layout->bBox.SW.y, lastPage.position.y);
    EXPECT_FLOAT_EQ(layout->bBox.width(), PageWidth);
}

TEST(LayoutTest, AnUpStemAndItsFlagAreInTheBoxOfTheNoteEvent)
{
    // An eighth note on C4, under the staff, has its stem up.
    auto document = Document::newDocument();
    insertNote(document, Fraction::zero(), {{1, 8}, NoteValueBase::eighth, 0});
    auto &voice = *document.parts[0]->staffs[0]->voices[0];
    document.setPitch(voice.events.begin()->second->as<NoteEvent>().notes[0], {0, 4, NoteStep::C});
    document.notify();

    auto systems = systemsOf(std::move(document));
    auto &staff = *systems[0]->children[1]->children[0];
    auto it = std::ranges::find_if(staff.children, [](auto &element) { return element->template is<NoteEventLayout>(); });
    ASSERT_NE(it, staff.children.end());
    auto &noteEvent = (*it)->as<NoteEventLayout>();
    auto &note = noteEvent.children[0]->as<NoteLayout>();

    ASSERT_TRUE(noteEvent.stemUp());
    // The stem reaches more than three staff spaces above the notehead, and the flag hangs right of it.
    EXPECT_GT(noteEvent.bBox.NE.y, note.bBox.NE.y + 3);
    EXPECT_GT(noteEvent.bBox.NE.x, note.bBox.NE.x);
}

TEST(LayoutTest, StemsEndAtTheirBeamInAStretchedLine)
{
    auto document = Document::newDocument();
    for (int i = 0; i < 12 * 8; ++i) {
        insertNote(document, Fraction(i, 8), {{1, 8}, NoteValueBase::eighth, 0});
    }
    document.notify();

    auto systems = systemsOf(std::move(document));
    ASSERT_LT(1, systems.size());
    auto &measure = systems[0]->children[1]->as<MeasureLayout>();
    EXPECT_NE(measure.distanceFactor, 1);
    auto &staff = measure.children[0]->as<StaffLayout>();
    ASSERT_EQ(staff.beams.size(), 2);
    for (const std::shared_ptr<Beam> &beam : staff.beams) {
        ASSERT_EQ(beam->noteEvents.size(), 4);
        EXPECT_FALSE(beam->stemUp());
        for (auto &noteEvent : beam->noteEvents) {
            EXPECT_FLOAT_EQ(noteEvent->bottom(), beam->yAt(noteEvent->stemPosition()));
        }
    }
}

TEST(LayoutTest, KeepsAGapBetweenNotesInALineThatIsTooWide)
{
    auto document = Document::newDocument();
    for (int i = 0; i < 16; ++i) {
        insertNote(document, Fraction(i, 16), {{1, 16}, NoteValueBase::_16th, 0});
    }
    // Only the lines before the last one are fitted to the page.
    insertNote(document, {1, 1}, {{1, 1}, NoteValueBase::whole, 0});
    document.notify();

    auto layout = inflate(std::move(document), pageFormat(25));
    auto &measure = layout->children[0]->children[0]->children[1]->as<MeasureLayout>();
    ASSERT_EQ(measure.distanceFactor, 0);
    const NoteEventLayout *previous = nullptr;
    for (auto &element : measure.children[0]->children) {
        if (!element->is<NoteEventLayout>()) {
            continue;
        }
        auto &noteEvent = element->as<NoteEventLayout>();
        if (previous) {
            EXPECT_LE(0.49f, noteEvent.bBox.SW.x - previous->bBox.NE.x);
        }
        previous = &noteEvent;
    }
}

TEST(LayoutTest, SpacesNotesByTheGoldenRatio)
{
    auto document = Document::newDocument();
    insertNote(document, {0, 1}, {{1, 2}, NoteValueBase::half, 0});
    insertNote(document, {1, 2}, {{1, 4}, NoteValueBase::quarter, 0});
    insertNote(document, {3, 4}, {{1, 8}, NoteValueBase::eighth, 0});
    insertNote(document, {7, 8}, {{1, 16}, NoteValueBase::_16th, 0});
    insertNote(document, {15, 16}, {{1, 16}, NoteValueBase::_16th, 0});
    document.notify();

    auto distances = noteDistances(std::move(document));
    ASSERT_EQ(distances.size(), 4);
    EXPECT_NEAR(distances[0] / distances[1], 1.618, 0.001);
    EXPECT_NEAR(distances[1] / distances[2], 1.618, 0.001);
    EXPECT_NEAR(distances[2] / distances[3], 1.618, 0.001);
}

TEST(LayoutTest, KeepsTheGoldenRatioInAStretchedLine)
{
    // Eighths and 16ths in every measure, and a sharp on the third eighth, which fits in its distance.
    auto document = Document::newDocument();
    for (int measure = 0; measure < 8; ++measure) {
        for (int i = 0; i < 4; ++i) {
            insertNote(document, Fraction(measure * 8 + i, 8), {{1, 8}, NoteValueBase::eighth, 0});
        }
        for (int i = 0; i < 8; ++i) {
            insertNote(document, Fraction(measure * 16 + 8 + i, 16), {{1, 16}, NoteValueBase::_16th, 0});
        }
    }
    document.parts[0]->staffs[0]->voices[0]->events.find({1, 4})->second->as<NoteEvent>().notes[0]->pitch.alter = 1;
    document.notify();

    auto systems = systemsOf(document);
    ASSERT_LT(1, systems.size());
    EXPECT_LT(1.1f, systems[0]->children[1]->as<MeasureLayout>().distanceFactor);
    auto format = pageFormat(PageWidth);
    EXPECT_NEAR(systems[0]->bBox.width(), format.size.width - format.margin * 2, 0.01);

    auto distances = noteDistances(std::move(document));
    ASSERT_EQ(distances.size(), 11);
    for (int i = 0; i < 4; ++i) {
        EXPECT_NEAR(distances[i] / distances[5], 1.618, 0.001);
    }
}

TEST(LayoutTest, SpacesNotesByTheShortestOfAllVoices)
{
    auto document = Document::newDocument();
    for (int i = 0; i < 8; ++i) {
        insertNote(document, Fraction(i, 8), {{1, 8}, NoteValueBase::eighth, 0});
    }
    insertNote(document, {0, 1}, {{1, 1}, NoteValueBase::whole, 0}, document.parts[0]->staffs[0]->voices[1]);
    document.notify();

    auto distances = noteDistances(std::move(document));
    ASSERT_EQ(distances.size(), 7);
    for (auto distance : distances) {
        EXPECT_NEAR(distance, distances[0], 0.001);
    }
}

TEST(LayoutTest, AnAccidentalWidensOnlyADistanceThatItDoesNotFitIn)
{
    // The second note of four is a sharp.
    auto distances = [](Fraction length, NoteValueBase base) {
        auto document = Document::newDocument();
        for (int i = 0; i < 4; ++i) {
            insertNote(document, length * Fraction(i, 1), {length, base, 0});
        }
        std::next(document.parts[0]->staffs[0]->voices[0]->events.begin())->second->as<NoteEvent>().notes[0]->pitch.alter = 1;
        document.notify();
        return noteDistances(std::move(document));
    };
    auto quarters = distances({1, 4}, NoteValueBase::quarter);
    EXPECT_NEAR(quarters[0], quarters[2], 0.001);
    auto sixteenths = distances({1, 16}, NoteValueBase::_16th);
    EXPECT_LT(sixteenths[2] + 0.5f, sixteenths[0]);
}

TEST(LayoutTest, RebuildsTheMeasuresWhoseBeamsChangeWithTheMeter)
{
    // A measure of 3/4 and one of 6/8 have the same length and the same notes, but other beams.
    auto document = Document::newDocument();
    auto setMeter = [](Document &document, int count, int unit) {
        document.setTimeSignature(std::make_shared<TimeSignature>(ID::generate(), Fraction(0, 1), static_cast<int16_t>(count), static_cast<int16_t>(unit)));
    };
    setMeter(document, 3, 4);
    for (int i = 0; i < 12; ++i) {
        insertNote(document, Fraction(i, 8), {{1, 8}, NoteValueBase::eighth, 0});
    }
    document.notify();

    Relayout relayout(std::move(document));
    auto beamsOfMeasure2 = [&]() { return relayout.columns()[2]->children[0]->as<StaffLayout>().beams.size(); };
    EXPECT_EQ(beamsOfMeasure2(), 1);

    setMeter(*relayout.document, 6, 8);
    relayout.document->notify();
    EXPECT_EQ(beamsOfMeasure2(), 2);
}

TEST(LayoutTest, KeepsSystemsApartByTheirBoxesAndTheirLines)
{
    auto layout = inflate(quarterNotes(), pageFormat(PageWidth));
    auto &page = *layout->children[0];
    ASSERT_GE(page.children.size(), 2u);

    for (std::size_t i = 1; i < page.children.size(); ++i) {
        auto &above = page.children[i - 1]->as<SystemLayout>();
        auto &below = page.children[i]->as<SystemLayout>();
        auto boxGap = (above.position.y + above.bBox.SW.y) - (below.position.y + below.bBox.NE.y);
        auto lineGap = (above.position.y + above.bottomLine()) - (below.position.y + below.topLine());
        EXPECT_GE(boxGap, 2 - 1e-4);
        EXPECT_GE(lineGap, 8 - 1e-4);
        // One of them decides the place.
        EXPECT_TRUE(std::abs(boxGap - 2) < 1e-4 || std::abs(lineGap - 8) < 1e-4);
    }
}

TEST(LayoutTest, TimesInAMeasureAreFromItsStart)
{
    auto systems = systemsOf(quarterNotes());
    auto &secondMeasure = systems[0]->children[2]->as<MeasureLayout>();
    ASSERT_EQ(secondMeasure.measureNumber, 2);

    std::vector<Fraction> times;
    for (auto &element : secondMeasure.children[0]->children) {
        if (element->is<NoteEventLayout>()) {
            times.push_back(element->as<NoteEventLayout>().time);
        }
    }
    EXPECT_EQ(times, (std::vector<Fraction>{{0, 4}, {1, 4}, {2, 4}, {3, 4}}));
}

TEST(LayoutTest, ReusesTheMeasuresThatDoNotChange)
{
    Relayout relayout(wholeNotes({1, 2, 4}));
    auto before = relayout.measures();

    insertNote(*relayout.document, Fraction(2, 1), {{1, 1}, NoteValueBase::whole, 0});
    auto after = relayout.measures();

    ASSERT_EQ(after.size(), 4u);
    EXPECT_EQ(after[0], before[0]);
    EXPECT_EQ(after[1], before[1]);
    EXPECT_NE(after[2], before[2]);
    EXPECT_EQ(after[3], before[3]);
}

TEST(LayoutTest, ReusesEveryMeasureWhenOnlyThePageWidthChanges)
{
    Relayout relayout(quarterNotes());
    auto before = relayout.measures();
    auto after = relayout.measures(PageWidth * 2);

    EXPECT_EQ(after, before);
}

TEST(LayoutTest, BreaksLinesAgainFromTheNaturalWidths)
{
    // The measures from the cache are still stretched for the lines of the narrow page.
    Relayout relayout(quarterNotes());
    auto narrow = relayout.lineStarts(PageWidth);
    auto wide = relayout.lineStarts(PageWidth * 2);

    EXPECT_LT(wide.size(), narrow.size());
    EXPECT_EQ(wide, Relayout(quarterNotes()).lineStarts(PageWidth * 2));
    EXPECT_EQ(relayout.lineStarts(PageWidth), narrow);
}

TEST(LayoutTest, GivesEqualMeasuresTheirOwnLayouts)
{
    Relayout relayout(wholeNotes({4}));

    for (int run = 0; run < 2; ++run) {
        auto measures = relayout.measures();
        ASSERT_EQ(measures.size(), 4u);
        EXPECT_NE(measures[0], measures[1]);
        EXPECT_NE(measures[1], measures[2]);
        EXPECT_NE(measures[0], measures[2]);
    }
}

TEST(LayoutTest, RebuildsTheMeasuresThatAClefChangeReaches)
{
    Relayout relayout(wholeNotes({1, 2, 3, 4}));
    auto before = relayout.measures();

    auto staff = relayout.document->parts[0]->staffs[0];
    relayout.document->setClef(staff, std::make_shared<ClefEvent>(ID::generate(), Fraction(2, 1), ClefSign::F, 2));
    auto after = relayout.measures();

    // The clef change at the barline goes to the end of measure 2, and moves the notes from measure 3 on.
    ASSERT_EQ(after.size(), 4u);
    EXPECT_EQ(after[0], before[0]);
    EXPECT_NE(after[1], before[1]);
    EXPECT_NE(after[2], before[2]);
    EXPECT_NE(after[3], before[3]);
}

TEST(LayoutTest, ReusesTheSystemHeaders)
{
    Relayout relayout(quarterNotes());
    auto before = relayout.columns();

    insertNote(*relayout.document, Fraction(12, 1), {{1, 4}, NoteValueBase::quarter, 0});
    auto after = relayout.columns();

    ASSERT_TRUE(before[0]->is<SystemHeaderLayout>());
    EXPECT_EQ(after[0], before[0]);
}

TEST(LayoutTest, DrawsATabStaffUnderTheFiveLineStaffInBoth)
{
    Relayout relayout(wholeNotes({1}));
    auto part = relayout.document->parts[0];
    auto staff = part->staffs[0];
    relayout.document->setTuning(part, GuitarTuning.tuning);
    relayout.document->setNotation(staff, StaffNotation::Both);

    auto columns = relayout.columns();
    for (auto &column : columns) {
        ASSERT_EQ(column->children.size(), 2u);
        auto &standard = column->children[0]->as<StaffLayout>();
        auto &tab = column->children[1]->as<StaffLayout>();
        EXPECT_EQ(standard.row, StaffRow::Standard);
        EXPECT_EQ(tab.row, StaffRow::Tab);
        EXPECT_EQ(tab.rowIndex, 1);
        EXPECT_EQ(tab.stringCount, 6);
        // The tab staff starts 5 staff spaces under the bottom line of the five-line staff.
        EXPECT_FLOAT_EQ(tab.position.y + tab.topLine(), standard.position.y + standard.bottomLine() - 5);
    }
    EXPECT_TRUE(columns[0]->children[1]->children[0]->is<TabClefLayout>());
}

TEST(LayoutTest, DrawsAFiveLineStaffForAPartWithoutATuning)
{
    Relayout relayout(wholeNotes({1}));
    relayout.document->setNotation(relayout.document->parts[0]->staffs[0], StaffNotation::Tab);

    for (auto &column : relayout.columns()) {
        ASSERT_EQ(column->children.size(), 1u);
        EXPECT_EQ(column->children[0]->as<StaffLayout>().row, StaffRow::Standard);
    }
}

TEST(LayoutTest, RebuildsTheMeasuresWhenTheNotationOrATabPositionChanges)
{
    Relayout relayout(wholeNotes({1, 2}));
    auto part = relayout.document->parts[0];
    relayout.document->setTuning(part, GuitarTuning.tuning);
    auto standard = relayout.measures();

    relayout.document->setNotation(part->staffs[0], StaffNotation::Tab);
    auto tab = relayout.measures();
    ASSERT_EQ(tab.size(), 2u);
    EXPECT_NE(tab[0], standard[0]);
    EXPECT_NE(tab[1], standard[1]);

    auto &note = relayout.document->parts[0]->staffs[0]->voices[0]->events.begin()->second->as<NoteEvent>().notes[0];
    // The document has no method to change a tab position yet.
    note->tab = TabPosition{2, 1};
    auto withFret = relayout.measures();
    EXPECT_NE(withFret[0], tab[0]);
    EXPECT_EQ(withFret[1], tab[1]);
}

TEST(LayoutTest, TurnsTheStemsOfATabStaffByTheFretsOrTheVoices)
{
    auto document = Document::newDocument();
    auto part = document.parts[0];
    auto staff = part->staffs[0];
    document.setTuning(part, GuitarTuning.tuning);
    document.setNotation(staff, StaffNotation::Tab);
    auto insertFret = [&](int voice, Fraction time, int string) {
        auto noteEvent = std::make_shared<NoteEvent>();
        noteEvent->id = ID::generate();
        noteEvent->time = time;
        noteEvent->duration = {1, 4};
        auto note = std::make_shared<Note>();
        note->id = ID::generate();
        note->pitch = {0, 4, NoteStep::C};
        note->tab = TabPosition{string, 0};
        noteEvent->notes.push_back(note);
        document.insertEvent(staff->voices[voice], noteEvent);
    };
    // Measure 1 has one voice, with a fret on the top string and one on the bottom string.
    // Measure 2 has two voices, both on the top string.
    insertFret(0, {0, 4}, 1);
    insertFret(0, {1, 4}, 6);
    insertFret(0, {4, 4}, 1);
    insertFret(1, {4, 4}, 1);
    document.notify();

    std::vector<bool> stemsUp;
    for (auto &system : systemsOf(std::move(document))) {
        for (auto &measure : system->children) {
            for (auto &row : measure->children) {
                for (auto &element : row->children) {
                    if (element->is<TabNoteEventLayout>()) {
                        stemsUp.push_back(element->as<TabNoteEventLayout>().stemUp());
                    }
                }
            }
        }
    }
    EXPECT_EQ(stemsUp, (std::vector{false, true, true, false}));
}

TEST(LayoutTest, LeavesAKeyChangeAtTheLineStartToTheHeader)
{
    auto document = quarterNotes();
    for (auto measure : {2, 3}) {
        document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(measure - 1, 1), int16_t(2)));
    }
    auto systems = systemsOf(std::move(document));

    // Measure 3 starts the second line, and measure 2 is inside the first.
    ASSERT_EQ(firstMeasureOf(*systems[1]), 3);

    auto hasKeySignature = [](const Layout &columns) {
        return std::ranges::any_of(columns.children[0]->children, [](auto &element) { return element->template is<KeySignatureLayout>(); });
    };
    for (auto &system : systems) {
        for (auto &child : system->children) {
            if (child->is<MeasureLayout>()) {
                auto number = child->as<MeasureLayout>().measureNumber;
                EXPECT_EQ(hasKeySignature(*child), number == 2) << "measure " << number;
            }
        }
    }
    EXPECT_TRUE(hasKeySignature(*systems[1]->children[0]));

    // The first line ends with a courtesy key signature, and the others do not.
    EXPECT_TRUE(systems[0]->children.back()->is<SystemCourtesyLayout>());
    EXPECT_TRUE(hasKeySignature(*systems[0]->children.back()));
    // A tie over the line break ends where the last measure ends, before the courtesy key signature.
    EXPECT_FLOAT_EQ(systems[0]->right(), systems[0]->children.back()->position.x);
    for (auto &system : systems | std::views::drop(1)) {
        EXPECT_TRUE(system->children.back()->is<MeasureLayout>());
    }
}

TEST(LayoutTest, CancelsTheOldKeyWithNaturals)
{
    // The staff positions of the key change in measure 2 of the treble staff, from `from` to `to`.
    auto keyChange = [](int from, int to) {
        auto document = quarterNotes();
        document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(0, 1), int16_t(from)));
        document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(1, 1), int16_t(to)));
        auto systems = systemsOf(std::move(document));

        auto &measure = systems[0]->children[2]->as<MeasureLayout>();
        EXPECT_EQ(measure.measureNumber, 2);
        for (auto &element : measure.children[0]->children) {
            if (element->is<KeySignatureLayout>()) {
                auto &keySignature = element->as<KeySignatureLayout>();
                return std::pair(keySignature.naturalStaffPositions, keySignature.staffPositions);
            }
        }
        return std::pair(std::vector<int>{}, std::vector<int>{});
    };

    // F#, C# and G# in the treble clef are at 4, 1 and 5, and Bb and Eb at 0 and 3.
    EXPECT_EQ(keyChange(3, 1), std::pair(std::vector<int>{1, 5}, std::vector<int>{4}));
    EXPECT_EQ(keyChange(2, -1), std::pair(std::vector<int>{4, 1}, std::vector<int>{0}));
    EXPECT_EQ(keyChange(-2, 0), std::pair(std::vector<int>{0, 3}, std::vector<int>{}));
    EXPECT_EQ(keyChange(1, 3), std::pair(std::vector<int>{}, std::vector<int>{4, 1, 5}));
}
