#include "Command.h"

#include "ContextResolver.h"
#include "Document.h"
#include "Editor.h"
#include "PitchSpelling.h"
#include "Type.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <iterator>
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
    if (editor.slur) {
        slurFrom = editor.chordBeforeCursor();
    }

    // See docs/decisions/0011-tuplet-groups.md for how chords fill tuplets.
    auto ratio = editor.selectedTuplet;
    if (ratio) {
        noteEvent->duration.time *= Fraction(ratio->normal, ratio->actual);
    }
    shift = noteEvent->duration.time;

    if (auto tuplet = voice->tupletAt(cursor.time)) {
        // A chord in a tuplet fills the part up to the next event, and moves nothing.
        // TODO: Nest a tuplet of another ratio, or of none, in the tuplet.
        auto next = voice->events.lower_bound(cursor.time);
        auto limit = next == voice->events.end() ? tuplet->end() : std::min(tuplet->end(), next->first);
        auto sameRatio = ratio && *ratio == TupletRatio{tuplet->actual, tuplet->normal};
        hasRoom = sameRatio && cursor.time + noteEvent->duration.time <= limit;
        shift = Fraction::zero();
    }
    else if (ratio) {
        // The tuplet takes the time of the notes it replaces: three eighths of a triplet take two eighths.
        newTuplet = std::make_shared<TupletGroup>(ID::generate(), cursor.time, editor.selectedNoteValue.time * Fraction(ratio->normal, 1), ratio->actual, ratio->normal);
        shift = newTuplet->duration;
    }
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
    if (shift != Fraction::zero()) {
        editor.document->shiftEvents(voice, cursor.time, shift);
    }
    if (newTuplet) {
        editor.document->addTuplet(voice, newTuplet);
    }
    editor.document->insertEvent(voice, noteEvent);
    for (auto &[note, wasTied] : tiesFrom) {
        editor.document->setTied(note, true);
    }
    if (finished) {
        applySlur(editor);
    }
    editor.document->notify();

    editor.selectedIDs = {noteEvent->id};
    editor.cursor = cursor;
    if (finished) {
        editor.cursor.time += noteEvent->duration.time;
    }
}

void ChordCommand::undo(Editor &editor)
{
    editor.document->removeEvent(noteEvent);
    if (newTuplet) {
        editor.document->removeTuplet(newTuplet);
    }
    if (shift != Fraction::zero()) {
        editor.document->shiftEvents(voice, cursor.time, -shift);
    }
    for (auto &[note, wasTied] : tiesFrom) {
        editor.document->setTied(note, wasTied);
    }
    if (slur && slurEndBefore) {
        editor.document->setSlurEnd(slur, *slurEndBefore);
    }
    else if (slur) {
        editor.document->removeSlur(slur);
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

bool ChordCommand::fits() const
{
    return hasRoom;
}

// The notes of the chord are in the order they were added, so the last one is the note added last.
void ChordCommand::removeLastNote(Editor &editor)
{
    editor.document->removeNote(noteEvent->notes.back());
    editor.document->notify();
}

std::size_t ChordCommand::noteCount() const
{
    return noteEvent->notes.size();
}

ID ChordCommand::firstNoteID() const
{
    return noteEvent->notes.front()->id;
}

ID ChordCommand::lastNoteID() const
{
    return noteEvent->notes.back()->id;
}

void ChordCommand::moveNotes(Editor &editor, const std::vector<ID> &noteIDs, int delta, PitchStep step)
{
    for (auto &note : noteEvent->notes) {
        if (std::ranges::find(noteIDs, note->id) != noteIDs.end()) {
            editor.document->setPitch(note, movedPitch(*editor.document, *note, delta, step));
        }
    }
    editor.document->notify();
}

void ChordCommand::finish(Editor &editor)
{
    finished = true;
    slurToChordBefore(editor);
    editor.cursor.time += noteEvent->duration.time;
}

// Consecutive chords in slur share one slur, and a chord with the same pitches as the one before is tied to it instead.
// A slur that reaches the chord before goes on over such a tie.
// It waits for the chord to be finished, when its pitches are final.
void ChordCommand::slurToChordBefore(Editor &editor)
{
    if (!slurFrom || noteEvent->notes.empty() || !tiesFrom.empty()) {
        return;
    }

    auto pitchesOf = [](const NoteEvent &event) {
        std::vector<Pitch> pitches;
        for (auto &note : event.notes) {
            pitches.push_back(note->pitch);
        }
        std::ranges::sort(pitches, {}, [](auto &pitch) { return semitones(pitch); });
        return pitches;
    };
    auto samePitches = pitchesOf(*slurFrom) == pitchesOf(*noteEvent);
    if (samePitches) {
        for (auto &note : slurFrom->notes) {
            tiesFrom.push_back({note, note->tied});
            editor.document->setTied(note, true);
        }
    }

    auto it = std::ranges::find_if(voice->slurs, [&](auto &other) { return other->end == slurFrom->id; });
    if (it != voice->slurs.end()) {
        slur = *it;
        slurEndBefore = slur->end;
    }
    else if (!samePitches) {
        slur = std::make_shared<Slur>(ID::generate(), slurFrom->id, noteEvent->id);
    }
    applySlur(editor);
    editor.document->notify();
}

void ChordCommand::applySlur(Editor &editor)
{
    if (slur && slurEndBefore) {
        editor.document->setSlurEnd(slur, noteEvent->id);
    }
    else if (slur) {
        editor.document->addSlur(voice, slur);
    }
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

DeleteEventCommand::DeleteEventCommand(Editor &editor, std::shared_ptr<VoiceEvent> event)
    : voice(event->parent.lock()), event(event), selectedIDs(editor.selectedIDs), cursor(editor.cursor)
{
    auto it = std::ranges::find_if(voice->events, [&](auto &pair) { return pair.second == event; });
    auto before = it == voice->events.begin() ? nullptr : std::prev(it)->second;
    auto after = std::next(it) == voice->events.end() ? nullptr : std::next(it)->second;

    shiftFrom = event->time;
    shift = event->duration.time;
    if (auto tuplet = voice->tupletAt(event->time)) {
        auto alone = std::ranges::none_of(voice->events, [&](auto &pair) {
            return pair.second != event && tuplet->time <= pair.first && pair.first < tuplet->end();
        });
        emptiedTuplet = alone ? tuplet : nullptr;
        shiftFrom = tuplet->time;
        shift = alone ? tuplet->duration : Fraction::zero();
    }

    if (event->is<NoteEvent>() && before && before->is<NoteEvent>()) {
        for (auto &note : before->as<NoteEvent>().notes) {
            auto tiedHere = std::ranges::any_of(event->as<NoteEvent>().notes, [&](auto &other) { return other->pitch == note->pitch; });
            if (note->tied && tiedHere) {
                tiesTo.push_back(note);
            }
        }
    }

    for (auto &slur : voice->slurs) {
        if (slur->start == event->id) {
            auto removed = !after || after->id == slur->end;
            slurChanges.push_back({slur, removed, slur->start, slur->end, after ? after->id : ID::zero(), slur->end});
        }
        else if (slur->end == event->id) {
            auto removed = !before || before->id == slur->start;
            slurChanges.push_back({slur, removed, slur->start, slur->end, slur->start, before ? before->id : ID::zero()});
        }
    }
}

void DeleteEventCommand::execute(Editor &editor)
{
    for (auto &note : tiesTo) {
        editor.document->setTied(note, false);
    }
    for (auto &change : slurChanges) {
        if (change.removed) {
            editor.document->removeSlur(change.slur);
        }
        else {
            editor.document->setSlurStart(change.slur, change.newStart);
            editor.document->setSlurEnd(change.slur, change.newEnd);
        }
    }
    editor.document->removeEvent(event);
    if (emptiedTuplet) {
        editor.document->removeTuplet(emptiedTuplet);
    }
    if (shift != Fraction::zero()) {
        editor.document->shiftEvents(voice, shiftFrom, -shift);
    }
    editor.document->notify();

    editor.selectedIDs.clear();
    editor.cursor = cursor;
    editor.cursor.time = emptiedTuplet ? emptiedTuplet->time : event->time;
}

void DeleteEventCommand::undo(Editor &editor)
{
    if (shift != Fraction::zero()) {
        editor.document->shiftEvents(voice, shiftFrom, shift);
    }
    if (emptiedTuplet) {
        editor.document->addTuplet(voice, emptiedTuplet);
    }
    editor.document->insertEvent(voice, event);
    for (auto &note : tiesTo) {
        editor.document->setTied(note, true);
    }
    for (auto &change : slurChanges) {
        if (change.removed) {
            editor.document->addSlur(voice, change.slur);
        }
        else {
            editor.document->setSlurStart(change.slur, change.oldStart);
            editor.document->setSlurEnd(change.slur, change.oldEnd);
        }
    }
    editor.document->notify();

    editor.selectedIDs = selectedIDs;
    editor.cursor = cursor;
}

std::string DeleteEventCommand::description()
{
    return std::format("DeleteEventCommand(event.id={})", event->id);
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
