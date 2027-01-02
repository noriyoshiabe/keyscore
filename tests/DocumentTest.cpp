#include "core/Document.h"
#include "core/Tuning.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

namespace {

class RecordingObserver : public Document::Observer {
public:
    std::vector<ChangeSet> notified;

    void update(Document &document, const ChangeSet &changes) override
    {
        notified.push_back(changes);
    }
};

std::shared_ptr<NoteEvent> makeNoteEvent(Fraction time, Fraction duration)
{
    auto noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = time;
    noteEvent->duration = duration;

    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    noteEvent->notes.push_back(note);

    return noteEvent;
}

class DocumentTest : public testing::Test {
protected:
    Document document = Document::newDocument();
    std::shared_ptr<Part> part = document.parts[0];
    std::shared_ptr<Staff> staff = part->staffs[0];
    std::shared_ptr<Voice> voice = staff->voices[0];
    std::shared_ptr<RecordingObserver> observer = std::make_shared<RecordingObserver>();

    void SetUp() override
    {
        document.addObserver(observer);
    }

    std::vector<Fraction> eventTimes()
    {
        std::vector<Fraction> times;
        for (auto &[time, event] : voice->events) {
            EXPECT_EQ(time, event->time);
            times.push_back(time);
        }
        return times;
    }
};

}

TEST_F(DocumentTest, NewDocumentLinksStaffAndVoiceToTheirParents)
{
    EXPECT_EQ(staff->parent.lock(), part);
    EXPECT_EQ(voice->parent.lock(), staff);
}

TEST_F(DocumentTest, AddStaffCoversTheWholePiece)
{
    auto newStaff = std::make_shared<Staff>();
    newStaff->id = ID::generate();
    document.addStaff(part, newStaff);
    document.notify();

    EXPECT_EQ(part->staffs.back(), newStaff);
    EXPECT_EQ(newStaff->parent.lock(), part);
    EXPECT_EQ(observer->notified.back(), (ChangeSet{{0, 1}, std::nullopt}));
}

TEST_F(DocumentTest, InsertEventSetsParentsAndRecordsItsRange)
{
    auto noteEvent = makeNoteEvent({1, 4}, {1, 2});
    document.insertEvent(voice, noteEvent);
    document.notify();

    EXPECT_EQ(noteEvent->parent.lock(), voice);
    EXPECT_EQ(noteEvent->notes[0]->parent.lock(), noteEvent);
    ASSERT_EQ(observer->notified.size(), 1u);
    EXPECT_EQ(observer->notified[0], (ChangeSet{{1, 4}, Fraction(3, 4)}));
}

TEST_F(DocumentTest, RemoveEventRecordsItsRange)
{
    auto noteEvent = makeNoteEvent({1, 4}, {1, 4});
    document.insertEvent(voice, noteEvent);
    document.notify();

    document.removeEvent(noteEvent);
    document.notify();

    EXPECT_TRUE(voice->events.empty());
    ASSERT_EQ(observer->notified.size(), 2u);
    EXPECT_EQ(observer->notified[1], (ChangeSet{{1, 4}, Fraction(1, 2)}));
}

TEST_F(DocumentTest, ShiftEventsMovesEventsFromTheGivenTime)
{
    for (auto time : {Fraction(0, 1), Fraction(1, 4), Fraction(1, 2)}) {
        document.insertEvent(voice, makeNoteEvent(time, {1, 4}));
    }
    document.notify();

    document.shiftEvents(voice, {1, 4}, {1, 8});
    document.notify();
    EXPECT_EQ(eventTimes(), (std::vector<Fraction>{{0, 1}, {3, 8}, {5, 8}}));
    EXPECT_EQ(observer->notified.back(), (ChangeSet{{1, 4}, std::nullopt}));

    document.shiftEvents(voice, {3, 8}, {-1, 8});
    document.notify();
    EXPECT_EQ(eventTimes(), (std::vector<Fraction>{{0, 1}, {1, 4}, {1, 2}}));
    EXPECT_EQ(observer->notified.back(), (ChangeSet{{1, 4}, std::nullopt}));
}

TEST_F(DocumentTest, ClefChangeCoversUntilTheNextClef)
{
    auto clefAt = [](Fraction time) {
        auto clefEvent = std::make_shared<ClefEvent>();
        clefEvent->id = ID::generate();
        clefEvent->time = time;
        return clefEvent;
    };

    document.setClef(staff, clefAt({2, 1}));
    document.notify();
    EXPECT_EQ(observer->notified.back(), (ChangeSet{{2, 1}, std::nullopt}));

    auto clefEvent = clefAt({1, 1});
    document.setClef(staff, clefEvent);
    document.notify();
    EXPECT_EQ(observer->notified.back(), (ChangeSet{{1, 1}, Fraction(2, 1)}));
    EXPECT_EQ(clefEvent->parent.lock(), staff);
}

TEST_F(DocumentTest, KeySignatureChangeCoversUntilTheNextKeySignature)
{
    document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(2, 1), 2));
    document.notify();
    EXPECT_EQ(observer->notified.back(), (ChangeSet{{2, 1}, std::nullopt}));

    document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(1, 1), -1));
    document.notify();
    EXPECT_EQ(observer->notified.back(), (ChangeSet{{1, 1}, Fraction(2, 1)}));
}

TEST_F(DocumentTest, NotifySendsTheUnionOfChangesOnce)
{
    document.insertEvent(voice, makeNoteEvent({1, 1}, {1, 4}));
    document.insertEvent(voice, makeNoteEvent({1, 4}, {1, 4}));
    document.notify();
    document.notify();

    ASSERT_EQ(observer->notified.size(), 1u);
    EXPECT_EQ(observer->notified[0], (ChangeSet{{1, 4}, Fraction(5, 4)}));
}

TEST_F(DocumentTest, SlurCoversItsEventsAndMovesItsEnd)
{
    auto first = makeNoteEvent({0, 1}, {1, 4});
    auto second = makeNoteEvent({1, 4}, {1, 4});
    auto third = makeNoteEvent({1, 2}, {1, 4});
    for (auto &event : {first, second, third}) {
        document.insertEvent(voice, event);
    }
    document.notify();

    auto slur = std::make_shared<Slur>(ID::generate(), first->id, second->id);
    document.addSlur(voice, slur);
    document.notify();

    EXPECT_EQ(slur->parent.lock(), voice);
    EXPECT_EQ(observer->notified.back(), (ChangeSet{{0, 1}, Fraction(1, 2)}));

    document.setSlurEnd(slur, third->id);
    document.notify();

    EXPECT_EQ(slur->end, third->id);
    EXPECT_EQ(observer->notified.back(), (ChangeSet{{0, 1}, Fraction(3, 4)}));

    document.removeSlur(slur);
    document.notify();

    EXPECT_TRUE(voice->slurs.empty());
}

TEST_F(DocumentTest, AddStaffGivesItFourVoices)
{
    auto newStaff = std::make_shared<Staff>();
    newStaff->id = ID::generate();
    document.addStaff(part, newStaff);

    ASSERT_EQ(newStaff->voices.size(), static_cast<std::size_t>(VoiceCount));
    for (auto &voice : newStaff->voices) {
        EXPECT_EQ(voice->parent.lock(), newStaff);
    }
}

TEST_F(DocumentTest, ShiftEventsMovesTupletsWithTheEvents)
{
    auto early = std::make_shared<TupletGroup>(ID::generate(), Fraction(0, 1), Fraction(1, 4), 3, 2);
    auto late = std::make_shared<TupletGroup>(ID::generate(), Fraction(1, 2), Fraction(1, 4), 3, 2);
    document.addTuplet(voice, early);
    document.addTuplet(voice, late);

    document.shiftEvents(voice, {1, 4}, {1, 8});

    EXPECT_EQ(early->time, Fraction(0, 1));
    EXPECT_EQ(late->time, Fraction(5, 8));
    EXPECT_EQ(voice->tuplets.at(Fraction(5, 8)), late);

    document.removeTuplet(late);

    EXPECT_EQ(voice->tuplets.size(), 1u);
}

TEST_F(DocumentTest, KeepsTheMinimumNumberOfMeasures)
{
    EXPECT_EQ(document.measureCount(), 1);

    document.setMinimumMeasureCount(4);
    document.notify();
    EXPECT_EQ(document.measureCount(), 4);
    ASSERT_EQ(observer->notified.size(), 1u);
    EXPECT_EQ(observer->notified[0], (ChangeSet{Fraction(1, 1), std::nullopt}));

    // In 4/4, an event in measure 6 makes the piece longer.
    document.insertEvent(voice, makeNoteEvent(Fraction(5, 1), Fraction(1, 4)));
    EXPECT_EQ(document.measureCount(), 6);
}

TEST_F(DocumentTest, TuningAndNotationCoverTheWholePiece)
{
    document.setTuning(part, GuitarTuning.tuning);
    document.setOctaveTransposition(part, GuitarTuning.octaveTransposition);
    document.setNotation(staff, StaffNotation::Both);
    document.notify();

    EXPECT_EQ(part->tuning.size(), 6);
    EXPECT_EQ(part->octaveTransposition, -1);
    EXPECT_EQ(staff->notation, StaffNotation::Both);
    EXPECT_EQ(observer->notified.back(), (ChangeSet{{0, 1}, std::nullopt}));
}

TEST_F(DocumentTest, PartsAreInsertedMovedAndRemoved)
{
    auto above = std::make_shared<Part>();
    auto below = std::make_shared<Part>();
    document.insertPart(above, 0);
    document.addPart(below);
    EXPECT_EQ(document.parts, (std::vector{above, part, below}));

    document.movePart(above, 2);
    EXPECT_EQ(document.parts, (std::vector{part, below, above}));

    document.removePart(below);
    EXPECT_EQ(document.parts, (std::vector{part, above}));

    document.notify();
    ASSERT_EQ(observer->notified.size(), 1u);
    EXPECT_EQ(observer->notified[0], (ChangeSet{Fraction::zero(), std::nullopt}));
}
