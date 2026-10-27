#include "Command.h"

#include "Document.h"
#include "Editor.h"
#include "Type.h"

#include <algorithm>
#include <format>
#include <memory>
#include <string>

NoteCommand::NoteCommand(Editor &editor, NoteStep step)
{
    // PROVISIONAL: Always writes to the first voice of the first part at octave 4.
    // Should use the cursor (part, staff, voice, time) and infer the octave from context.

    noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = editor.caretTime;
    noteEvent->duration = editor.selectedNoteValue;
    noteEvent->parent = editor.document->parts[0]->voices[0];

    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    note->pitch.alter = 0;
    note->pitch.octave = 4;
    note->pitch.step = step;
    note->parent = noteEvent;

    noteEvent->notes.push_back(note);

    selectedIDs = editor.selectedIDs;
    caretTime = editor.caretTime;
}

void NoteCommand::execute(Editor &editor)
{
    // PROVISIONAL: Mutates `voice->events` directly and only appends at the caret.
    // Should go through the Document mutation API and shift later events (insert mode).

    auto voice = noteEvent->parent.lock();
    if (!voice) {
        return;
    }

    voice->events.insert({noteEvent->time, noteEvent});
    editor.document->notify();

    editor.selectedIDs = {noteEvent->id};
    editor.caretTime = caretTime + noteEvent->duration.time;
}

void NoteCommand::undo(Editor &editor)
{
    // PROVISIONAL: Mutates `voice->events` directly.
    // Should go through the Document mutation API, which also records the ChangeSet.

    auto voice = noteEvent->parent.lock();
    if (!voice) {
        return;
    }

    auto [begin, end] = voice->events.equal_range(noteEvent->time);
    auto it = std::find_if(begin, end, [&](const auto &pair) {
        return pair.second->id == noteEvent->id;
    });
    if (it == end) {
        return;
    }

    voice->events.erase(it);
    editor.document->notify();

    editor.selectedIDs = selectedIDs;
    editor.caretTime = caretTime;
}

std::string NoteCommand::description()
{
    // PROVISIONAL: Debug-only description; does not describe the note itself.
    return std::format("NoteCommand(noteEvent.id={})", noteEvent->id);
}
