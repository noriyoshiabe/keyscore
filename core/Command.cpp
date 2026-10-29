#include "Command.h"

#include "ContextResolver.h"
#include "Document.h"
#include "Editor.h"
#include "Type.h"

#include <format>
#include <memory>
#include <string>

NoteCommand::NoteCommand(Editor &editor, NoteStep step)
{
    selectedIDs = editor.selectedIDs;
    cursor = editor.cursor;

    voice = editor.cursorVoice();

    noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = cursor.time;
    noteEvent->duration = editor.selectedNoteValue;

    auto resolver = ContextResolver(*editor.document);
    auto octave = resolver.octaveFor(*voice, cursor.time, step);

    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    note->pitch.alter = resolver.alterAt(*editor.cursorStaff(), cursor.time, step, octave);
    note->pitch.octave = octave;
    note->pitch.step = step;

    noteEvent->notes.push_back(note);
}

void NoteCommand::execute(Editor &editor)
{
    editor.document->shiftEvents(voice, cursor.time, noteEvent->duration.time);
    editor.document->insertEvent(voice, noteEvent);
    editor.document->notify();

    editor.selectedIDs = {noteEvent->id};
    editor.cursor = cursor;
    editor.cursor.time += noteEvent->duration.time;
}

void NoteCommand::undo(Editor &editor)
{
    editor.document->removeEvent(noteEvent);
    editor.document->shiftEvents(voice, cursor.time, -noteEvent->duration.time);
    editor.document->notify();

    editor.selectedIDs = selectedIDs;
    editor.cursor = cursor;
}

std::string NoteCommand::description()
{
    // PROVISIONAL: Debug-only description; does not describe the note itself.
    return std::format("NoteCommand(noteEvent.id={})", noteEvent->id);
}
