#include "Command.h"

#include "Cursor.h"
#include "Document.h"
#include "Editor.h"
#include "Instrument.h"
#include "PitchSpelling.h"
#include "StringAssignment.h"
#include "Tuning.h"
#include "Type.h"
#include "Util.h"

#include <algorithm>
#include <cstddef>
#include <format>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

namespace {

// Such as "C#4" or "Bb3 (string 5, fret 1)".
std::string noteText(const Note &note)
{
    auto accidental = note.pitch.alter < 0 ? std::string(-note.pitch.alter, 'b') : std::string(note.pitch.alter, '#');
    auto text = std::format("{}{}{}", note.pitch.step, accidental, note.pitch.octave);
    if (note.tab) {
        text += std::format(" (string {}, fret {})", note.tab->string, note.tab->fret);
    }
    return text;
}

std::string notesText(const std::vector<std::shared_ptr<Note>> &notes)
{
    std::vector<std::string> texts;
    for (auto &note : notes) {
        texts.push_back(noteText(*note));
    }
    return util::join(texts, " ");
}

// The voice of `cursor`, numbered from 1 as the user sees them, at `time`.
std::string place(const Cursor &cursor, Fraction time)
{
    return std::format("part {}, staff {}, voice {}, time {}", cursor.part + 1, cursor.staff + 1, cursor.voice + 1, time);
}

template <typename T>
std::shared_ptr<T> at(const std::map<Fraction, std::shared_ptr<T>> &changes, Fraction time)
{
    auto it = changes.find(time);
    return it == changes.end() ? nullptr : it->second;
}

std::shared_ptr<Staff> makeStaff()
{
    auto staff = std::make_shared<Staff>();
    staff->id = ID::generate();
    return staff;
}

std::shared_ptr<ClefEvent> makeClefAtStart(const Instrument::Clef &clef)
{
    return std::make_shared<ClefEvent>(ClefEvent{.id = ID::generate(), .time = Fraction::zero(), .sign = clef.sign, .staffPosition = clef.staffPosition});
}

// Band scores write a guitar and a bass with both staves.
StaffNotation usualNotation(const Instrument &instrument)
{
    return instrument.tuning.tuning.empty() ? StaffNotation::Standard : StaffNotation::Both;
}

// The note events of a part, each voice in order of time.
std::vector<std::shared_ptr<NoteEvent>> chordsOf(const Part &part)
{
    std::vector<std::shared_ptr<NoteEvent>> chords;
    for (auto &staff : part.staffs) {
        for (auto &voice : staff->voices) {
            for (auto &[time, event] : voice->events) {
                if (event->is<NoteEvent>()) {
                    chords.push_back(std::static_pointer_cast<NoteEvent>(event));
                }
            }
        }
    }
    return chords;
}

}

Entry entryAtCursor(const Editor &editor)
{
    auto voice = editor.cursorVoice();
    auto cursor = editor.cursor;

    Entry entry;
    entry.duration = editor.selectedNoteValue.time;
    auto ratio = editor.selectedTuplet;
    if (ratio) {
        entry.duration *= Fraction(ratio->normal, ratio->actual);
    }
    entry.shift = entry.duration;

    if (auto tuplet = voice->tupletAt(cursor.time)) {
        // An entry in a tuplet fills the part up to the next event, and moves nothing.
        // TODO: Nest a tuplet of another ratio, or of none, in the tuplet.
        auto next = voice->events.lower_bound(cursor.time);
        auto limit = next == voice->events.end() ? tuplet->end() : std::min(tuplet->end(), next->first);
        if (!ratio || *ratio != TupletRatio{tuplet->actual, tuplet->normal}) {
            entry.refusal = std::format("The tuplet here is {}:{}, so type a note value with / {}", tuplet->actual, tuplet->normal, tuplet->actual);
        }
        else if (limit == cursor.time) {
            entry.refusal = "The tuplet has no empty part here";
        }
        else if (limit < cursor.time + entry.duration) {
            entry.refusal = "The note value is longer than the empty part of the tuplet";
        }
        entry.shift = Fraction::zero();
    }
    else if (ratio) {
        // The tuplet takes the time of the notes it replaces: three eighths of a triplet take two eighths.
        entry.newTuplet = std::make_shared<TupletGroup>(ID::generate(), cursor.time, editor.selectedNoteValue.time * Fraction(ratio->normal, 1), ratio->actual, ratio->normal);
        entry.shift = entry.newTuplet->duration;
    }
    return entry;
}

bool canExtend(const Voice &voice, const NoteEvent &before, Fraction cursorTime, const Entry &entry)
{
    return !entry.refusal && !entry.newTuplet && voice.tupletAt(before.time) == voice.tupletAt(cursorTime);
}

ExtendCommand::ExtendCommand(Editor &editor, std::shared_ptr<NoteEvent> before, Entry entry)
    : voice(editor.cursorVoice()), before(std::move(before)), entry(std::move(entry)), selectedIDs(editor.selectedIDs), cursor(editor.cursor)
{
    oldDuration = this->before->duration;
}

void ExtendCommand::execute(Editor &editor)
{
    if (entry.shift != Fraction::zero()) {
        editor.document->shiftEvents(voice, cursor.time, entry.shift);
    }
    editor.document->setDuration(before, oldDuration + entry.duration);
    editor.document->notify();

    editor.selectedIDs = {before->id};
    editor.cursor = cursor;
    editor.cursor.time += entry.duration;
}

void ExtendCommand::undo(Editor &editor)
{
    editor.document->setDuration(before, oldDuration);
    if (entry.shift != Fraction::zero()) {
        editor.document->shiftEvents(voice, cursor.time, -entry.shift);
    }
    editor.document->notify();

    editor.selectedIDs = selectedIDs;
    editor.cursor = cursor;
}

std::string ExtendCommand::description() const
{
    return std::format("Extend {} by {}, at {}", notesText(before->notes), entry.duration, place(cursor, before->time));
}

RestCommand::RestCommand(Editor &editor)
{
    voice = editor.cursorVoice();
    cursor = editor.cursor;
    entry = entryAtCursor(editor);

    auto &document = *editor.document;
    measuresBefore = document.minimumMeasureCount();
    measuresAfter = std::max(measuresBefore, document.timeTable.measuresUntil(cursor.time + entry.duration));
}

void RestCommand::execute(Editor &editor)
{
    auto &document = *editor.document;
    if (entry.shift != Fraction::zero()) {
        document.shiftEvents(voice, cursor.time, entry.shift);
    }
    if (entry.newTuplet) {
        document.addTuplet(voice, entry.newTuplet);
    }
    if (measuresAfter != measuresBefore) {
        document.setMinimumMeasureCount(measuresAfter);
    }
    document.notify();

    editor.cursor = cursor;
    editor.cursor.time += entry.duration;
}

void RestCommand::undo(Editor &editor)
{
    auto &document = *editor.document;
    if (measuresAfter != measuresBefore) {
        document.setMinimumMeasureCount(measuresBefore);
    }
    if (entry.newTuplet) {
        document.removeTuplet(entry.newTuplet);
    }
    if (entry.shift != Fraction::zero()) {
        document.shiftEvents(voice, cursor.time, -entry.shift);
    }
    document.notify();

    editor.cursor = cursor;
}

std::string RestCommand::description() const
{
    return std::format("Rest {}, at {}", entry.duration, place(cursor, cursor.time));
}

RemoveTimeCommand::RemoveTimeCommand(Editor &editor, Fraction time, Fraction duration, std::shared_ptr<TupletGroup> emptyTuplet)
    : voice(editor.cursorVoice()), cursor(editor.cursor), time(time), duration(duration), emptyTuplet(std::move(emptyTuplet))
{
}

void RemoveTimeCommand::execute(Editor &editor)
{
    if (emptyTuplet) {
        editor.document->removeTuplet(emptyTuplet);
    }
    editor.document->shiftEvents(voice, time + duration, -duration);
    editor.document->notify();

    editor.cursor = cursor;
    editor.cursor.time = time;
}

void RemoveTimeCommand::undo(Editor &editor)
{
    editor.document->shiftEvents(voice, time, duration);
    if (emptyTuplet) {
        editor.document->addTuplet(voice, emptyTuplet);
    }
    editor.document->notify();

    editor.cursor = cursor;
}

std::string RemoveTimeCommand::description() const
{
    return std::format("Remove the rest {}, at {}", duration, place(cursor, time));
}

ChordCommand::ChordCommand(Editor &editor)
{
    selectedIDs = editor.selectedIDs;
    cursor = editor.cursor;

    voice = editor.cursorVoice();
    entry = entryAtCursor(editor);

    noteEvent = std::make_shared<NoteEvent>();
    noteEvent->id = ID::generate();
    noteEvent->time = cursor.time;
    noteEvent->duration = entry.duration;
    if (editor.slur) {
        slurFrom = editor.chordBeforeCursor();
    }
}

ChordCommand::ChordCommand(Editor &editor, int semitones)
    : ChordCommand(editor)
{
    noteEvent->notes.push_back(makeNote(editor, semitones));
    steps.push_back({.note = noteEvent->notes.back(), .added = true});
    placeOnStrings(editor);
}

ChordCommand::ChordCommand(Editor &editor, const NoteEvent &tiedFrom)
    : ChordCommand(editor)
{
    for (auto &from : tiedFrom.notes) {
        auto note = std::make_shared<Note>();
        note->id = ID::generate();
        note->pitch = from->pitch;
        note->tab = from->tab;
        noteEvent->notes.push_back(note);
        steps.push_back({.note = note, .added = true});
        fixedNotes.insert(note->id);
        tiesFrom.push_back({from, from->tied});
    }
}

ChordCommand::ChordCommand(Editor &editor, TabPosition tab)
    : ChordCommand(editor)
{
    noteEvent->notes.push_back(makeNote(editor, tab));
    steps.push_back({.note = noteEvent->notes.back(), .added = true});
    fixedNotes.insert(noteEvent->notes.back()->id);
}

// Redo runs this too, with the notes that were added while the chord was open.
void ChordCommand::execute(Editor &editor)
{
    if (entry.shift != Fraction::zero()) {
        editor.document->shiftEvents(voice, cursor.time, entry.shift);
    }
    if (entry.newTuplet) {
        editor.document->addTuplet(voice, entry.newTuplet);
    }
    if (extended) {
        editor.document->setDuration(extended, extendedDurationBefore + noteEvent->duration);
    }
    else {
        editor.document->insertEvent(voice, noteEvent);
    }
    for (auto &[note, wasTied] : tiesFrom) {
        editor.document->setTied(note, true);
    }
    if (finished) {
        applySlur(editor);
    }
    editor.document->notify();

    editor.selectedIDs = {extended ? extended->id : noteEvent->id};
    editor.cursor = cursor;
    if (finished) {
        editor.cursor.time += noteEvent->duration;
    }
}

void ChordCommand::undo(Editor &editor)
{
    if (extended) {
        editor.document->setDuration(extended, extendedDurationBefore);
    }
    else {
        editor.document->removeEvent(noteEvent);
    }
    if (entry.newTuplet) {
        editor.document->removeTuplet(entry.newTuplet);
    }
    if (entry.shift != Fraction::zero()) {
        editor.document->shiftEvents(voice, cursor.time, -entry.shift);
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

ID ChordCommand::addNote(Editor &editor, int semitones)
{
    auto note = makeNote(editor, semitones);
    auto samePitch = [&](auto &other) { return ::semitones(other->pitch) == semitones; };
    if (auto it = std::ranges::find_if(noteEvent->notes, samePitch); it != noteEvent->notes.end()) {
        return (*it)->id;
    }

    editor.document->addNote(noteEvent, note);
    steps.push_back({.note = note, .added = true});
    placeOnStrings(editor);
    editor.document->notify();
    return note->id;
}

ID ChordCommand::addNote(Editor &editor, TabPosition tab)
{
    auto note = makeNote(editor, tab);
    Step step = {.note = note, .added = true};
    auto sameString = std::ranges::find_if(noteEvent->notes, [&](auto &note) { return note->tab && note->tab->string == tab.string; });
    if (sameString != noteEvent->notes.end()) {
        step.replaced = *sameString;
        step.replacedIndex = static_cast<std::size_t>(sameString - noteEvent->notes.begin());
        editor.document->removeNote(*sameString);
    }

    editor.document->addNote(noteEvent, note);
    steps.push_back(step);
    fixedNotes.insert(note->id);
    placeOnStrings(editor);
    editor.document->notify();
    return note->id;
}

bool ChordCommand::canUndoStep() const
{
    if (steps.empty()) {
        return false;
    }
    auto &step = steps.back();
    return !step.added || step.replaced || 1 < noteEvent->notes.size();
}

void ChordCommand::undoStep(Editor &editor)
{
    auto step = steps.back();
    steps.pop_back();

    if (!step.added) {
        editor.document->setTab(step.note, step.oldTab);
        if (!step.wasFixed) {
            fixedNotes.erase(step.note->id);
        }
        // The cursor went with the note, and comes back with it.
        if (step.oldTab) {
            editor.cursor.string = step.oldTab->string;
        }
        editor.document->notify();
        return;
    }

    editor.document->removeNote(step.note);
    // The note that it took the place of goes back where it was, so that the notes stay in the order they were added.
    if (step.replaced) {
        editor.document->addNote(noteEvent, step.replaced);
        std::ranges::rotate(noteEvent->notes.begin() + static_cast<std::ptrdiff_t>(step.replacedIndex), noteEvent->notes.end() - 1, noteEvent->notes.end());
    }
    placeOnStrings(editor);
    editor.document->notify();
}

ID ChordCommand::firstNoteID() const
{
    return noteEvent->notes.front()->id;
}

ID ChordCommand::lastNoteID() const
{
    for (auto &step : std::views::reverse(steps)) {
        if (step.added && step.note->parent.lock() == noteEvent) {
            return step.note->id;
        }
    }
    return noteEvent->notes.back()->id;
}

void ChordCommand::changePitches(Editor &editor, const std::vector<ID> &noteIDs, const std::function<Pitch(const Note &)> &newPitch)
{
    for (auto &note : noteEvent->notes) {
        if (std::ranges::find(noteIDs, note->id) == noteIDs.end()) {
            continue;
        }
        editor.document->setPitch(note, newPitch(*note));
        // A note that keeps its string goes on keeping it while the string plays its pitch.
        if (fixedNotes.contains(note->id)) {
            auto tab = tabAfterPitchChange(*note);
            if (tab && note->tab && tab->string == note->tab->string) {
                editor.document->setTab(note, tab);
            }
            else {
                fixedNotes.erase(note->id);
            }
        }
    }
    placeOnStrings(editor);
    editor.document->notify();
}

void ChordCommand::moveNoteToString(Editor &editor, std::shared_ptr<Note> note, TabPosition tab)
{
    steps.push_back({.note = note, .added = false, .oldTab = note->tab, .wasFixed = fixedNotes.contains(note->id)});
    editor.document->setTab(note, tab);
    fixedNotes.insert(note->id);
    editor.document->notify();
}

void ChordCommand::finish(Editor &editor)
{
    finished = true;
    slurToChordBefore(editor);
    editor.cursor.time += noteEvent->duration;
}

// Consecutive chords in slur share one slur, and a chord with the same pitches as the one before is tied to it instead.
// A slur that reaches the chord before goes on over such a tie.
// It waits for the chord to be finished, when its pitches are final.
void ChordCommand::slurToChordBefore(Editor &editor)
{
    if (!slurFrom || !tiesFrom.empty()) {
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
    // The same pitches make the chord before longer, as one tied note. The slur that ends there stays.
    if (samePitches && canExtend(*voice, *slurFrom, cursor.time, entry)) {
        extended = slurFrom;
        extendedDurationBefore = slurFrom->duration;
        editor.document->removeEvent(noteEvent);
        editor.document->setDuration(extended, extendedDurationBefore + noteEvent->duration);
        editor.document->notify();
        editor.selectedIDs = {extended->id};
        return;
    }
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

// Before the chord is entered, its notes are not in the document yet, and get their places directly.
void ChordCommand::placeOnStrings(Editor &editor)
{
    auto tabs = chooseStrings(*voice, cursor.time, noteEvent->notes, [&](const Note &note) { return fixedNotes.contains(note.id); });
    for (std::size_t i = 0; i < tabs.size(); ++i) {
        auto &note = noteEvent->notes[i];
        if (note->tab == tabs[i]) {
            continue;
        }
        if (note->parent.lock()) {
            editor.document->setTab(note, tabs[i]);
        }
        else {
            note->tab = tabs[i];
        }
    }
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

std::string ChordCommand::description() const
{
    return std::format("Chord {}, {}, at {}", notesText(noteEvent->notes), noteEvent->duration, place(cursor, cursor.time));
}

std::shared_ptr<Note> ChordCommand::makeNote(Editor &editor, int semitones) const
{
    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    note->pitch = usualPitch(*editor.document, *editor.cursorStaff(), cursor.time, semitones);
    return note;
}

DeleteEventCommand::DeleteEventCommand(Editor &editor, std::shared_ptr<VoiceEvent> event)
    : voice(event->parent.lock()), event(event), selectedIDs(editor.selectedIDs), cursor(editor.cursor)
{
    auto it = std::ranges::find_if(voice->events, [&](auto &pair) { return pair.second == event; });
    auto before = it == voice->events.begin() ? nullptr : std::prev(it)->second;
    auto after = std::next(it) == voice->events.end() ? nullptr : std::next(it)->second;

    shiftFrom = event->time;
    shift = event->duration;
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

std::string DeleteEventCommand::description() const
{
    auto noteEvent = event->cast<NoteEvent>();
    return std::format("Delete {}, {}, at {}", noteEvent ? notesText(noteEvent->notes) : "the event", event->duration, place(cursor, event->time));
}

AddPartCommand::AddPartCommand(Editor &editor, const Instrument &instrument, int index)
    : part(std::make_shared<Part>()), instrument(instrument), index(index), cursor(editor.cursor)
{
    part->id = ID::generate();
}

void AddPartCommand::execute(Editor &editor)
{
    auto &document = *editor.document;
    for (auto &clef : instrument.clefs) {
        auto staff = makeStaff();
        document.addStaff(part, staff);
        document.setClef(staff, makeClefAtStart(clef));
        document.setNotation(staff, usualNotation(instrument));
    }
    document.setPartName(part, instrument.name, instrument.shortName);
    document.setTuning(part, instrument.tuning.tuning);
    document.setOctaveTransposition(part, instrument.tuning.octaveTransposition);
    redo(editor);
}

void AddPartCommand::undo(Editor &editor)
{
    editor.document->removePart(part);
    editor.document->notify();
    editor.cursor = cursor;
}

void AddPartCommand::redo(Editor &editor)
{
    editor.document->insertPart(part, index);
    editor.document->notify();
    editor.cursor = {.part = index, .time = cursor.time};
}

std::string AddPartCommand::description() const
{
    return std::format("Add part {}, {}", index + 1, instrument.name);
}

RemovePartCommand::RemovePartCommand(Editor &editor)
    : part(editor.document->parts.at(editor.cursor.part)), selectedIDs(editor.selectedIDs), cursor(editor.cursor), minimumMeasureCount(editor.document->minimumMeasureCount())
{
}

void RemovePartCommand::execute(Editor &editor)
{
    auto &document = *editor.document;
    document.setMinimumMeasureCount(document.measureCount());
    document.removePart(part);
    document.notify();

    editor.selectedIDs.clear();
    // The cursor goes to the part that takes the place, or to the one above after the last part.
    editor.cursor = {.part = std::min(cursor.part, static_cast<int>(document.parts.size()) - 1), .time = cursor.time};
}

void RemovePartCommand::undo(Editor &editor)
{
    auto &document = *editor.document;
    document.insertPart(part, cursor.part);
    document.setMinimumMeasureCount(minimumMeasureCount);
    document.notify();

    editor.selectedIDs = selectedIDs;
    editor.cursor = cursor;
}

std::string RemovePartCommand::description() const
{
    return std::format("Remove part {}, {}", cursor.part + 1, part->name);
}

MovePartCommand::MovePartCommand(Editor &editor, int index)
    : part(editor.document->parts.at(editor.cursor.part)), index(index), cursor(editor.cursor)
{
}

void MovePartCommand::execute(Editor &editor)
{
    editor.document->movePart(part, index);
    editor.document->notify();
    editor.cursor = cursor;
    editor.cursor.part = index;
}

void MovePartCommand::undo(Editor &editor)
{
    editor.document->movePart(part, cursor.part);
    editor.document->notify();
    editor.cursor = cursor;
}

std::string MovePartCommand::description() const
{
    return std::format("Move part {} to {}", cursor.part + 1, index + 1);
}

InstrumentCommand::InstrumentCommand(Editor &editor, std::shared_ptr<Part> part, const Instrument &instrument)
    : part(part), instrument(instrument), selectedIDs(editor.selectedIDs), cursor(editor.cursor), oldName(part->name), oldShortName(part->shortName), oldTuning(part->tuning), oldOctaveTransposition(part->octaveTransposition)
{
    for (std::size_t i = 0; i < instrument.clefs.size(); ++i) {
        staffs.push_back(i < part->staffs.size() ? part->staffs[i] : makeStaff());
        clefs.push_back(makeClefAtStart(instrument.clefs[i]));
    }
    for (auto &staff : part->staffs) {
        oldStaffs.push_back({staff, staff->notation, at(staff->clefEvents, Fraction::zero())});
    }
    for (auto &chord : chordsOf(*part)) {
        for (auto &note : chord->notes) {
            oldTabs.push_back({note, note->tab});
        }
    }
}

void InstrumentCommand::execute(Editor &editor)
{
    auto &document = *editor.document;
    document.setPartName(part, instrument.name, instrument.shortName);
    document.setTuning(part, instrument.tuning.tuning);
    document.setOctaveTransposition(part, instrument.tuning.octaveTransposition);

    while (staffs.size() < part->staffs.size()) {
        document.removeStaff(part->staffs.back());
    }
    for (std::size_t i = 0; i < staffs.size(); ++i) {
        if (part->staffs.size() <= i) {
            document.addStaff(part, staffs[i]);
        }
        document.setClef(staffs[i], clefs[i]);
        // A part that had a tuning and has one again keeps the notation that was chosen for it.
        if (oldTuning.empty() || instrument.tuning.tuning.empty()) {
            document.setNotation(staffs[i], usualNotation(instrument));
        }
    }

    for (auto &[note, tab] : oldTabs) {
        auto played = tab && tab->string <= std::ssize(part->tuning);
        document.setTab(note, played ? tabPositionOn(part->tuning, tab->string, note->pitch) : std::nullopt);
    }
    if (!part->tuning.empty()) {
        for (auto &chord : chordsOf(*part)) {
            auto tabs = chooseStrings(*chord->parent.lock(), chord->time, chord->notes, [](const Note &note) { return note.tab.has_value(); });
            for (std::size_t i = 0; i < chord->notes.size(); ++i) {
                document.setTab(chord->notes[i], tabs[i]);
            }
        }
    }
    document.notify();

    editor.selectedIDs.clear();
    editor.cursor = cursor;
    editor.cursor.staff = std::min(cursor.staff, static_cast<int>(staffs.size()) - 1);
}

void InstrumentCommand::undo(Editor &editor)
{
    auto &document = *editor.document;
    document.setPartName(part, oldName, oldShortName);
    document.setTuning(part, oldTuning);
    document.setOctaveTransposition(part, oldOctaveTransposition);

    while (oldStaffs.size() < part->staffs.size()) {
        document.removeStaff(part->staffs.back());
    }
    for (std::size_t i = 0; i < oldStaffs.size(); ++i) {
        auto &[staff, notation, clef] = oldStaffs[i];
        if (part->staffs.size() <= i) {
            document.addStaff(part, staff);
        }
        document.setNotation(staff, notation);
        if (clef) {
            document.setClef(staff, clef);
        }
        else {
            document.removeClef(staff, Fraction::zero());
        }
    }
    for (auto &[note, tab] : oldTabs) {
        document.setTab(note, tab);
    }
    document.notify();

    editor.selectedIDs = selectedIDs;
    editor.cursor = cursor;
}

std::string InstrumentCommand::description() const
{
    return std::format("Change {} to {}", oldName.empty() ? "a part" : oldName, instrument.tuning.name.empty() ? instrument.name : instrument.tuning.name);
}

NotationCommand::NotationCommand(std::shared_ptr<Staff> staff, StaffNotation notation)
    : staff(staff), part(staff->parent.lock()), notation(notation), oldNotation(staff->notation), oldTuning(part->tuning), oldOctaveTransposition(part->octaveTransposition)
{
}

void NotationCommand::execute(Editor &editor)
{
    // The notes entered before the part had a tuning get strings, so that the tab staff shows them.
    if (oldTuning.empty()) {
        editor.document->setTuning(part, GuitarTuning.tuning);
        editor.document->setOctaveTransposition(part, GuitarTuning.octaveTransposition);
        placedNotes.clear();
        for (auto &partStaff : part->staffs) {
            for (auto &voice : partStaff->voices) {
                for (auto &[time, event] : voice->events) {
                    if (!event->is<NoteEvent>()) {
                        continue;
                    }
                    auto &notes = event->as<NoteEvent>().notes;
                    auto tabs = chooseStrings(*voice, time, notes, [](const Note &) { return false; });
                    for (std::size_t i = 0; i < notes.size(); ++i) {
                        editor.document->setTab(notes[i], tabs[i]);
                        placedNotes.push_back(notes[i]);
                    }
                }
            }
        }
    }
    editor.document->setNotation(staff, notation);
    editor.document->notify();
}

void NotationCommand::undo(Editor &editor)
{
    for (auto &note : placedNotes) {
        editor.document->setTab(note, std::nullopt);
    }
    editor.document->setTuning(part, oldTuning);
    editor.document->setOctaveTransposition(part, oldOctaveTransposition);
    editor.document->setNotation(staff, oldNotation);
    editor.document->notify();
}

std::string NotationCommand::description() const
{
    return std::format("Notation {}, of staff {}", notation, staff->id);
}

TabPositionCommand::TabPositionCommand(Editor &editor, std::shared_ptr<Note> note, TabPosition tab)
    : note(note), tab(tab), oldTab(note->tab), cursor(editor.cursor)
{
}

void TabPositionCommand::execute(Editor &editor)
{
    editor.document->setTab(note, tab);
    editor.document->notify();
}

void TabPositionCommand::undo(Editor &editor)
{
    editor.document->setTab(note, oldTab);
    editor.document->notify();
    editor.cursor = cursor;
}

void TabPositionCommand::changeAgain(Editor &editor, TabPosition tab)
{
    this->tab = tab;
    execute(editor);
}

std::string TabPositionCommand::description() const
{
    return std::format("Move {} to string {}, fret {}", noteText(*note), tab.string, tab.fret);
}

PitchCommand::PitchCommand(std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches)
    : newPitches(std::move(newPitches))
{
    for (auto &[note, pitch] : this->newPitches) {
        oldPitches.push_back({note, note->pitch});
        oldTabs.push_back(note->tab);
    }
}

void PitchCommand::execute(Editor &editor)
{
    for (auto &[note, pitch] : newPitches) {
        editor.document->setPitch(note, pitch);
        editor.document->setTab(note, tabAfterPitchChange(*note));
    }
    editor.document->notify();
}

void PitchCommand::undo(Editor &editor)
{
    for (std::size_t i = 0; i < oldPitches.size(); ++i) {
        auto &[note, pitch] = oldPitches[i];
        editor.document->setPitch(note, pitch);
        editor.document->setTab(note, oldTabs[i]);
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

std::string PitchCommand::description() const
{
    std::vector<std::string> changes;
    for (std::size_t i = 0; i < newPitches.size(); ++i) {
        auto oldNote = *oldPitches[i].first;
        oldNote.pitch = oldPitches[i].second;
        oldNote.tab.reset();
        auto newNote = oldNote;
        newNote.pitch = newPitches[i].second;
        changes.push_back(std::format("{} -> {}", noteText(oldNote), noteText(newNote)));
    }
    return std::format("Pitch {}", util::join(changes, ", "));
}

std::shared_ptr<Note> ChordCommand::makeNote(Editor &editor, TabPosition tab) const
{
    auto note = std::make_shared<Note>();
    note->id = ID::generate();
    note->pitch = fretPitch(*editor.document, *editor.cursorStaff(), cursor.time, tab);
    note->tab = tab;
    return note;
}

namespace {

template <typename T>
std::map<Fraction, std::shared_ptr<T>> fromTime(const std::map<Fraction, std::shared_ptr<T>> &changes, Fraction time)
{
    return {changes.lower_bound(time), changes.end()};
}

template <typename T>
std::vector<std::pair<int, std::shared_ptr<T>>> byMeasure(const TimeTable &timeTable, const std::map<Fraction, std::shared_ptr<T>> &changes)
{
    std::vector<std::pair<int, std::shared_ptr<T>>> numbered;
    for (auto &[time, change] : changes) {
        numbered.emplace_back(timeTable.measureForTime(time), change);
    }
    return numbered;
}

// A copy at another time, so that the old one stays as it was for undo.
template <typename T>
std::shared_ptr<T> movedTo(const T &change, Fraction time)
{
    auto moved = std::make_shared<T>(change);
    moved->time = time;
    return moved;
}

}

TimeSignatureCommand::TimeSignatureCommand(Fraction time, std::shared_ptr<TimeSignature> timeSignature)
    : time(time), timeSignature(timeSignature)
{
}

void TimeSignatureCommand::execute(Editor &editor)
{
    auto &document = *editor.document;
    auto &timeTable = document.timeTable;
    oldTimeSignatures = fromTime(timeTable.timeSignatures, time);
    oldKeySignatures = fromTime(document.keySignatures, time);
    oldBarlines = fromTime(document.barlines, time);

    auto laterTimeSignatures = byMeasure(timeTable, oldTimeSignatures);
    auto keySignatures = byMeasure(timeTable, oldKeySignatures);
    auto barlines = byMeasure(timeTable, oldBarlines);

    removeFromTime(document);
    if (timeSignature) {
        document.setTimeSignature(timeSignature);
    }
    // Each time signature sets the times of the measures after it, so they go in one by one, in order.
    for (auto &[measureNumber, change] : laterTimeSignatures) {
        if (time < change->time) {
            document.setTimeSignature(movedTo(*change, timeTable.timeForMeasure(measureNumber)));
        }
    }
    for (auto &[measureNumber, change] : keySignatures) {
        document.setKeySignature(movedTo(*change, timeTable.timeForMeasure(measureNumber)));
    }
    for (auto &[measureNumber, change] : barlines) {
        document.setBarline(movedTo(*change, timeTable.timeForMeasure(measureNumber)));
    }
    document.notify();
}

void TimeSignatureCommand::undo(Editor &editor)
{
    auto &document = *editor.document;
    removeFromTime(document);
    for (auto &[_, change] : oldTimeSignatures) {
        document.setTimeSignature(change);
    }
    for (auto &[_, change] : oldKeySignatures) {
        document.setKeySignature(change);
    }
    for (auto &[_, change] : oldBarlines) {
        document.setBarline(change);
    }
    document.notify();
}

void TimeSignatureCommand::removeFromTime(Document &document)
{
    for (auto &[changeTime, _] : fromTime(document.timeTable.timeSignatures, time)) {
        document.removeTimeSignature(changeTime);
    }
    for (auto &[changeTime, _] : fromTime(document.keySignatures, time)) {
        document.removeKeySignature(changeTime);
    }
    for (auto &[changeTime, _] : fromTime(document.barlines, time)) {
        document.removeBarline(changeTime);
    }
}

std::string TimeSignatureCommand::description() const
{
    if (!timeSignature) {
        return std::format("Remove the time signature, at time {}", time);
    }
    return std::format("Time signature {}/{}, at time {}", timeSignature->count, timeSignature->unit, time);
}

KeySignatureCommand::KeySignatureCommand(Editor &editor, Fraction time, std::shared_ptr<KeySignature> keySignature)
    : time(time), keySignature(keySignature), oldKeySignature(at(editor.document->keySignatures, time))
{
}

void KeySignatureCommand::execute(Editor &editor)
{
    if (keySignature) {
        editor.document->setKeySignature(keySignature);
    }
    else {
        editor.document->removeKeySignature(time);
    }
    editor.document->notify();
}

void KeySignatureCommand::undo(Editor &editor)
{
    if (oldKeySignature) {
        editor.document->setKeySignature(oldKeySignature);
    }
    else {
        editor.document->removeKeySignature(time);
    }
    editor.document->notify();
}

std::string KeySignatureCommand::description() const
{
    if (!keySignature) {
        return std::format("Remove the key signature, at time {}", time);
    }
    return std::format("Key signature of {} fifths, at time {}", keySignature->fifths, time);
}

BarlineCommand::BarlineCommand(Editor &editor, Fraction time, std::shared_ptr<Barline> barline)
    : time(time), barline(barline), oldBarline(at(editor.document->barlines, time))
{
}

void BarlineCommand::execute(Editor &editor)
{
    if (barline) {
        editor.document->setBarline(barline);
    }
    else {
        editor.document->removeBarline(time);
    }
    editor.document->notify();
}

void BarlineCommand::undo(Editor &editor)
{
    if (oldBarline) {
        editor.document->setBarline(oldBarline);
    }
    else {
        editor.document->removeBarline(time);
    }
    editor.document->notify();
}

std::string BarlineCommand::description() const
{
    if (!barline) {
        return std::format("Remove the barline, at time {}", time);
    }
    return std::format("Barline {}, at time {}", barline->barline, time);
}

ClefCommand::ClefCommand(std::shared_ptr<Staff> staff, Fraction time, std::shared_ptr<ClefEvent> clefEvent)
    : staff(staff), time(time), clefEvent(clefEvent), oldClefEvent(at(staff->clefEvents, time))
{
}

void ClefCommand::execute(Editor &editor)
{
    if (clefEvent) {
        editor.document->setClef(staff, clefEvent);
    }
    else {
        editor.document->removeClef(staff, time);
    }
    editor.document->notify();
}

void ClefCommand::undo(Editor &editor)
{
    if (oldClefEvent) {
        editor.document->setClef(staff, oldClefEvent);
    }
    else {
        editor.document->removeClef(staff, time);
    }
    editor.document->notify();
}

std::string ClefCommand::description() const
{
    if (!clefEvent) {
        return std::format("Remove the clef of staff {}, at time {}", staff->id, time);
    }
    return std::format("Clef {} on staff position {} of staff {}, at time {}", clefEvent->sign, clefEvent->staffPosition, staff->id, time);
}
