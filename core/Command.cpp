#include "Command.h"

#include "ContextResolver.h"
#include "Document.h"
#include "Editor.h"
#include "Type.h"

#include <cstdint>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

NoteCommand::NoteCommand(Editor &editor, NoteStep step, std::optional<int> alter)
{
    selectedIDs = editor.selectedIDs;
    cursor = editor.cursor;

    voice = editor.cursorVoice();

    noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = cursor.time;
    noteEvent->duration = editor.selectedNoteValue;

    auto resolver = ContextResolver(*editor.document);
    auto octave = editor.octave();

    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    note->pitch.alter = static_cast<int16_t>(alter.value_or(resolver.alterAt(*editor.cursorStaff(), cursor.time, step, octave)));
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
    editor.enteredChord = {noteEvent, editor.cursor};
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

PitchCommand::PitchCommand(std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches)
    : newPitches(std::move(newPitches))
{
    for (auto &[note, pitch] : this->newPitches) {
        oldPitches.push_back({note, note->pitch});
    }
}

void PitchCommand::execute(Editor &editor)
{
    for (auto &[note, pitch] : newPitches) {
        editor.document->setPitch(note, pitch);
    }
    editor.document->notify();
}

void PitchCommand::undo(Editor &editor)
{
    for (auto &[note, pitch] : oldPitches) {
        editor.document->setPitch(note, pitch);
    }
    editor.document->notify();
}

std::string PitchCommand::description()
{
    return std::format("PitchCommand(notes={})", newPitches.size());
}
