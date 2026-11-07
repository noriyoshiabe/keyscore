#include "core/ContextResolver.h"
#include "core/Document.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <memory>

namespace {

std::shared_ptr<NoteEvent> makeNoteEvent(Fraction time, Pitch pitch)
{
    auto noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = time;
    noteEvent->duration = {{1, 4}, NoteValueBase::quarter, 0};

    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    note->pitch = pitch;
    noteEvent->notes.push_back(note);

    return noteEvent;
}

std::shared_ptr<ClefEvent> makeClefEvent(Fraction time, ClefSign sign, int staffPosition)
{
    return std::make_shared<ClefEvent>(ID::generate(), time, sign, staffPosition);
}

class ContextResolverTest : public testing::Test {
protected:
    Document document = Document::newDocument();
    std::shared_ptr<Staff> staff = document.parts[0]->staffs[0];
    std::shared_ptr<Voice> voice = staff->voices[0];
    ContextResolver resolver{document};
};

}

TEST_F(ContextResolverTest, ClefAtIncludesAChangeAtThatTime)
{
    document.setClef(staff, makeClefEvent({1, 1}, ClefSign::F, 2));

    EXPECT_EQ(resolver.clefAt(*staff, {3, 4}).sign, ClefSign::G);
    EXPECT_EQ(resolver.clefAt(*staff, {1, 1}).sign, ClefSign::F);
    EXPECT_EQ(resolver.clefAt(*staff, {5, 1}).sign, ClefSign::F);
}

TEST_F(ContextResolverTest, ClefAtIsTrebleWithoutAClef)
{
    staff->clefEvents.clear();

    auto clef = resolver.clefAt(*staff, {0, 1});
    EXPECT_EQ(clef.sign, ClefSign::G);
    EXPECT_EQ(clef.staffPosition, -2);
}

TEST_F(ContextResolverTest, FifthsAndTimeSignatureAt)
{
    EXPECT_EQ(resolver.fifthsAt({0, 1}), 0);

    document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(1, 1), 3));
    EXPECT_EQ(resolver.fifthsAt({1, 2}), 0);
    EXPECT_EQ(resolver.fifthsAt({1, 1}), 3);
    EXPECT_EQ(resolver.fifthsBefore({1, 1}), 0);
    EXPECT_EQ(resolver.fifthsBefore({3, 2}), 3);

    EXPECT_EQ(resolver.timeSignatureAt({7, 1})->count, 4);
}

TEST_F(ContextResolverTest, StaffPositionFollowsTheClef)
{
    EXPECT_EQ(resolver.staffPosition(*staff, {0, 1}, {0, 4, NoteStep::B}), 0);
    EXPECT_EQ(resolver.staffPosition(*staff, {0, 1}, {0, 4, NoteStep::C}), -6);
    EXPECT_EQ(resolver.staffPosition(*staff, {0, 1}, {1, 4, NoteStep::C}), -6);

    document.setClef(staff, makeClefEvent({1, 1}, ClefSign::F, 2));
    EXPECT_EQ(resolver.staffPosition(*staff, {1, 1}, {0, 3, NoteStep::D}), 0);
    EXPECT_EQ(resolver.staffPosition(*staff, {1, 1}, {0, 4, NoteStep::C}), 6);

    document.setClef(staff, makeClefEvent({2, 1}, ClefSign::C, 0));
    EXPECT_EQ(resolver.staffPosition(*staff, {2, 1}, {0, 4, NoteStep::C}), 0);
}

TEST_F(ContextResolverTest, AlterAtFollowsTheKeySignature)
{
    document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(0, 1), 2));
    EXPECT_EQ(resolver.alterAt(*staff, {0, 1}, NoteStep::F, 4), 1);
    EXPECT_EQ(resolver.alterAt(*staff, {0, 1}, NoteStep::C, 5), 1);
    EXPECT_EQ(resolver.alterAt(*staff, {0, 1}, NoteStep::G, 4), 0);

    document.setKeySignature(std::make_shared<KeySignature>(ID::generate(), Fraction(1, 1), -2));
    EXPECT_EQ(resolver.alterAt(*staff, {1, 1}, NoteStep::B, 4), -1);
    EXPECT_EQ(resolver.alterAt(*staff, {1, 1}, NoteStep::E, 4), -1);
    EXPECT_EQ(resolver.alterAt(*staff, {1, 1}, NoteStep::A, 4), 0);
}

TEST_F(ContextResolverTest, AccidentalHoldsUntilTheBarline)
{
    document.insertEvent(voice, makeNoteEvent({1, 4}, {1, 4, NoteStep::F}));

    EXPECT_EQ(resolver.alterAt(*staff, {1, 4}, NoteStep::F, 4), 0);
    EXPECT_EQ(resolver.alterAt(*staff, {1, 2}, NoteStep::F, 4), 1);
    EXPECT_EQ(resolver.alterAt(*staff, {1, 2}, NoteStep::F, 5), 0);
    EXPECT_EQ(resolver.alterAt(*staff, {1, 1}, NoteStep::F, 4), 0);
}

TEST_F(ContextResolverTest, AccidentalInAnotherVoiceOfTheStaffHolds)
{
    auto otherVoice = std::make_shared<Voice>();
    otherVoice->id = ID::generate();
    document.addVoice(staff, otherVoice);
    document.insertEvent(otherVoice, makeNoteEvent({0, 1}, {-1, 4, NoteStep::B}));

    EXPECT_EQ(resolver.alterAt(*staff, {1, 2}, NoteStep::B, 4), -1);
}

TEST_F(ContextResolverTest, OctaveForIsNearestToTheMiddleLineWithoutANoteBefore)
{
    // The middle line of a treble clef is B4. F4 is a fourth below it, and E5 a fourth above it.
    EXPECT_EQ(resolver.octaveFor(*voice, {0, 1}, NoteStep::C), 5);
    EXPECT_EQ(resolver.octaveFor(*voice, {0, 1}, NoteStep::F), 4);
    EXPECT_EQ(resolver.octaveFor(*voice, {0, 1}, NoteStep::E), 5);

    // The middle line of a bass clef is D3.
    document.setClef(staff, makeClefEvent({0, 1}, ClefSign::F, 2));
    EXPECT_EQ(resolver.octaveFor(*voice, {0, 1}, NoteStep::D), 3);
    EXPECT_EQ(resolver.octaveFor(*voice, {0, 1}, NoteStep::G), 3);
    EXPECT_EQ(resolver.octaveFor(*voice, {0, 1}, NoteStep::A), 2);
}

TEST_F(ContextResolverTest, OctaveForIsNearestToTheNoteBefore)
{
    document.insertEvent(voice, makeNoteEvent({0, 1}, {0, 4, NoteStep::C}));
    document.insertEvent(voice, makeNoteEvent({1, 4}, {0, 5, NoteStep::A}));

    EXPECT_EQ(resolver.octaveFor(*voice, {1, 4}, NoteStep::F), 4);
    EXPECT_EQ(resolver.octaveFor(*voice, {1, 4}, NoteStep::G), 3);
    EXPECT_EQ(resolver.octaveFor(*voice, {1, 2}, NoteStep::C), 6);
    EXPECT_EQ(resolver.octaveFor(*voice, {1, 2}, NoteStep::E), 5);
}
