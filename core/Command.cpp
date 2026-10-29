#include "Command.h"

#include "Document.h"
#include "Editor.h"
#include "Type.h"

#include <format>
#include <memory>
#include <string>

NoteCommand::NoteCommand(Editor &editor, NoteStep step)
{
    // PROVISIONAL: Always writes to the first voice of the first part at octave 4.
    // Should use the cursor (part, staff, voice, time) and infer the octave from context.

    voice = editor.document->parts[0]->staffs[0]->voices[0];

    noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = editor.caretTime;
    noteEvent->duration = editor.selectedNoteValue;

    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    note->pitch.alter = 0;
    note->pitch.octave = 4;
    note->pitch.step = step;

    noteEvent->notes.push_back(note);

    selectedIDs = editor.selectedIDs;
    caretTime = editor.caretTime;
}

void NoteCommand::execute(Editor &editor)
{
    editor.document->shiftEvents(voice, caretTime, noteEvent->duration.time);
    editor.document->insertEvent(voice, noteEvent);
    editor.document->notify();

    editor.selectedIDs = {noteEvent->id};
    editor.caretTime = caretTime + noteEvent->duration.time;
}

void NoteCommand::undo(Editor &editor)
{
    editor.document->removeEvent(noteEvent);
    editor.document->shiftEvents(voice, caretTime, -noteEvent->duration.time);
    editor.document->notify();

    editor.selectedIDs = selectedIDs;
    editor.caretTime = caretTime;
}

std::string NoteCommand::description()
{
    // PROVISIONAL: Debug-only description; does not describe the note itself.
    return std::format("NoteCommand(noteEvent.id={})", noteEvent->id);
}
