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

ChordCommand::ChordCommand(Editor &editor)
{
    selectedIDs = editor.selectedIDs;
    cursor = editor.cursor;

    voice = editor.cursorVoice();

    noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = cursor.time;
    noteEvent->duration = editor.selectedNoteValue;
}

ChordCommand::ChordCommand(Editor &editor, NoteStep step, std::optional<int> alter)
    : ChordCommand(editor)
{
    noteEvent->notes.push_back(makeNote(editor, step, alter));
}

ChordCommand::ChordCommand(Editor &editor, const NoteEvent &tiedFrom)
    : ChordCommand(editor)
{
    for (auto &from : tiedFrom.notes) {
        auto note = std::make_shared<Note>();
        note->id = ID::generate();
        note->pitch = from->pitch;
        noteEvent->notes.push_back(note);
        tiesFrom.push_back({from, from->tied});
    }
}

// Redo runs this too, with the notes that were added while the chord was open.
void ChordCommand::execute(Editor &editor)
{
    editor.document->shiftEvents(voice, cursor.time, noteEvent->duration.time);
    editor.document->insertEvent(voice, noteEvent);
    for (auto &[note, wasTied] : tiesFrom) {
        editor.document->setTied(note, true);
    }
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
    for (auto &[note, wasTied] : tiesFrom) {
        editor.document->setTied(note, wasTied);
    }
    editor.document->notify();

    editor.selectedIDs = selectedIDs;
    editor.cursor = cursor;
}

ID ChordCommand::addNote(Editor &editor, NoteStep step, std::optional<int> alter)
{
    auto note = makeNote(editor, step, alter);
    auto samePitch = [&](auto &other) { return other->pitch.step == note->pitch.step && semitones(other->pitch) == semitones(note->pitch); };
    if (auto it = std::ranges::find_if(noteEvent->notes, samePitch); it != noteEvent->notes.end()) {
        return (*it)->id;
    }

    editor.document->addNote(noteEvent, note);
    editor.document->notify();
    return note->id;
}

ID ChordCommand::firstNoteID() const
{
    return noteEvent->notes.front()->id;
}

void ChordCommand::moveNotes(Editor &editor, const std::vector<ID> &noteIDs, int delta)
{
    for (auto &note : noteEvent->notes) {
        if (std::ranges::find(noteIDs, note->id) != noteIDs.end()) {
            editor.document->setPitch(note, movedPitch(*editor.document, *note, delta));
        }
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

bool PitchCommand::changesSameNotes(const std::vector<std::pair<std::shared_ptr<Note>, Pitch>> &newPitches) const
{
    return std::ranges::equal(this->newPitches, newPitches, {}, [](auto &pair) { return pair.first; }, [](auto &pair) { return pair.first; });
}

void PitchCommand::changeAgain(Editor &editor, std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches)
{
    this->newPitches = std::move(newPitches);
    execute(editor);
}

std::string PitchCommand::description()
{
    return std::format("PitchCommand(notes={})", newPitches.size());
}
