#include "core/Editor.h"
#include "core/Document.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <memory>
#include <vector>

namespace {

std::vector<NoteStep> steps(const Voice &voice)
{
    std::vector<NoteStep> result;
    for (auto &[time, event] : voice.events) {
        result.push_back(event->as<NoteEvent>().notes[0]->pitch.step);
    }
    return result;
}

}

TEST(EditorTest, NoteInsertsAndUndoRemovesTheGap)
{
    auto editor = std::make_shared<Editor>();
    editor->document = std::make_shared<Document>(Document::newDocument());
    auto &voice = *editor->document->parts[0]->staffs[0]->voices[0];

    editor->noteValue({{1, 4}, NoteValueBase::quarter, 0});
    editor->note(NoteStep::C);
    editor->note(NoteStep::D);

    editor->caretTime = {1, 4};
    editor->note(NoteStep::E);

    EXPECT_EQ(steps(voice), (std::vector{NoteStep::C, NoteStep::E, NoteStep::D}));
    EXPECT_EQ(voice.events.rbegin()->first, Fraction(1, 2));
    EXPECT_EQ(editor->caretTime, Fraction(1, 2));

    editor->undo();

    EXPECT_EQ(steps(voice), (std::vector{NoteStep::C, NoteStep::D}));
    EXPECT_EQ(voice.events.rbegin()->first, Fraction(1, 4));
    EXPECT_EQ(editor->caretTime, Fraction(1, 4));
}
