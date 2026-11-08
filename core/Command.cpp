#include "Command.h"

#include "ContextResolver.h"
#include "Document.h"
#include "Editor.h"
#include "PitchSpelling.h"
#include "Type.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

ChordCommand::ChordCommand(Editor &editor, NoteStep step, std::optional<int> alter)
{
    selectedIDs = editor.selectedIDs;
    cursor = editor.cursor;

    voice = editor.cursorVoice();

    noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = cursor.time;
    noteEvent->duration = editor.selectedNoteValue;
    noteEvent->notes.push_back(makeNote(editor, step, alter));
}

// Redo runs this too, with the notes that were added while the chord was open.
void ChordCommand::execute(Editor &editor)
{
    editor.document->shiftEvents(voice, cursor.time, noteEvent->duration.time);
    editor.document->insertEvent(voice, noteEvent);
    editor.document->notify();

    editor.selectedIDs = {noteEvent->id};
    editor.cursor = cursor;
    if (finished) {
        editor.cursor.time += noteEvent->duration.time;
        editor.enteredChord = {noteEvent, editor.cursor};
    }
}

void ChordCommand::undo(Editor &editor)
{
    editor.document->removeEvent(noteEvent);
    editor.document->shiftEvents(voice, cursor.time, -noteEvent->duration.time);
    editor.document->notify();

    editor.selectedIDs = selectedIDs;
    editor.cursor = cursor;
}

void ChordCommand::addNote(Editor &editor, NoteStep step, std::optional<int> alter)
{
    auto note = makeNote(editor, step, alter);
    auto samePitch = [&](auto &other) { return semitones(other->pitch) == semitones(note->pitch) && other->pitch.step == note->pitch.step; };
    if (std::ranges::any_of(noteEvent->notes, samePitch)) {
        return;
    }

    editor.document->addNote(noteEvent, note);
    editor.document->notify();
}

void ChordCommand::moveOctave(Editor &editor, int delta)
{
    for (auto &note : noteEvent->notes) {
        auto pitch = note->pitch;
        pitch.octave = static_cast<int16_t>(pitch.octave + delta);
        editor.document->setPitch(note, pitch);
    }
    editor.document->notify();
}

void ChordCommand::finish(Editor &editor)
{
    finished = true;
    editor.cursor.time += noteEvent->duration.time;
    editor.enteredChord = {noteEvent, editor.cursor};
}

std::string ChordCommand::description()
{
    // PROVISIONAL: Debug-only description; does not describe the note itself.
    return std::format("ChordCommand(noteEvent.id={})", noteEvent->id);
}

std::shared_ptr<Note> ChordCommand::makeNote(Editor &editor, NoteStep step, std::optional<int> alter) const
{
    auto octave = editor.octave();
    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    note->pitch.alter = static_cast<int16_t>(alter.value_or(ContextResolver(*editor.document).alterAt(*editor.cursorStaff(), cursor.time, step, octave)));
    note->pitch.octave = static_cast<int16_t>(octave);
    note->pitch.step = step;
    return note;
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
