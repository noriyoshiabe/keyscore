#include "Editor.h"

#include "Command.h"
#include "ContextResolver.h"
#include "Document.h"
#include "Instrument.h"
#include "PitchSpelling.h"
#include "RhythmSpelling.h"
#include "StringAssignment.h"
#include "Type.h"
#include "Util.h"

#include <algorithm>
#include <cstdint>
#include <expected>
#include <format>
#include <iterator>
#include <memory>
#include <optional>
#include <ranges>
#include <set>
#include <stack>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace {

// Prints `command` after `what` was done to it, or to a step of it.
void trace(std::string_view what, const Command &command)
{
    util::debugln(util::debug_category::edit, "{}: {}", what, command.description());
}

// The note of `event` that a tie between it and an event next to it joins to a note of `pitch`, or nullptr.
std::shared_ptr<Note> noteWithPitch(const VoiceEvent &event, const Pitch &pitch)
{
    if (!event.is<NoteEvent>()) {
        return nullptr;
    }
    auto &notes = event.as<NoteEvent>().notes;
    auto it = std::ranges::find_if(notes, [&](auto &note) { return note->pitch == pitch; });
    return it == notes.end() ? nullptr : *it;
}

// The notes that ties join with `note`, and `note` itself, in order of time.
std::vector<std::shared_ptr<Note>> tiedNotes(const Voice &voice, const std::shared_ptr<Note> &note)
{
    auto touches = [](const VoiceEvent &before, const VoiceEvent &after) { return before.time + before.duration == after.time; };
    auto event = voice.events.find(note->parent.lock()->time);

    std::vector<std::shared_ptr<Note>> notes = {note};
    for (auto it = event; it != voice.events.begin() && touches(*std::prev(it)->second, *it->second); --it) {
        auto before = noteWithPitch(*std::prev(it)->second, note->pitch);
        if (!before || !before->tied) {
            break;
        }
        notes.insert(notes.begin(), before);
    }
    for (auto it = event; notes.back()->tied && std::next(it) != voice.events.end() && touches(*it->second, *std::next(it)->second); ++it) {
        auto after = noteWithPitch(*std::next(it)->second, note->pitch);
        if (!after) {
            break;
        }
        notes.push_back(after);
    }
    return notes;
}

// Whether a part has everything that a change to `instrument` would give it.
bool isInstrument(const Part &part, const Instrument &instrument)
{
    auto hasClef = [](const std::shared_ptr<Staff> &staff, const Instrument::Clef &clef) {
        auto it = staff->clefEvents.find(Fraction::zero());
        return it != staff->clefEvents.end() && it->second->sign == clef.sign && it->second->staffPosition == clef.staffPosition;
    };
    return part.name == instrument.name && part.shortName == instrument.shortName && part.tuning == instrument.tuning.tuning && part.octaveTransposition == instrument.tuning.octaveTransposition && std::ranges::equal(part.staffs, instrument.clefs, hasClef);
}

}

Editor::Editor()
{
    selectedNoteValue = {{1, 1}, NoteValueBase::whole, 0};
}

void Editor::addObserver(std::shared_ptr<Observer> observer)
{
    observers.push_back(observer);
}

std::shared_ptr<Staff> Editor::cursorStaff() const
{
    return document->parts.at(cursor.part)->staffs.at(cursor.staff);
}

std::shared_ptr<Voice> Editor::cursorVoice() const
{
    return cursorStaff()->voices.at(cursor.voice);
}

StaffRow Editor::cursorRow() const
{
    auto rows = rowsOf(*cursorStaff());
    return std::ranges::find(rows, cursor.row) != rows.end() ? cursor.row : rows.front();
}

int Editor::cursorString() const
{
    auto stringCount = static_cast<int>(document->parts.at(cursor.part)->tuning.size());
    return std::clamp(cursor.string, 1, std::max(stringCount, 1));
}

void Editor::notify()
{
    std::erase_if(observers, [&](auto &&weak) {
        if (auto observer = weak.lock()) {
            observer->update(*this);
            return false;
        }
        return true;
    });
}

void Editor::execute(std::shared_ptr<Command> command)
{
    endJoining();
    redoStack = {};
    command->execute(*this);
    trace("Execute", *command);
    undoStack.push(command);
    notify();
}

bool Editor::canUndo()
{
    return !undoStack.empty();
}

bool Editor::canRedo()
{
    return !redoStack.empty();
}

bool Editor::isModified() const
{
    auto lastCommand = undoStack.empty() ? nullptr : undoStack.top();
    return lastCommand != savedCommand;
}

// The saved command must not change anymore, so the next pitch move does not join it.
// An open chord changes too, so the caller finishes it first.
void Editor::markSaved()
{
    endJoining();
    savedCommand = undoStack.empty() ? nullptr : undoStack.top();
    notify();
}

// In an open chord, undo takes back its last step, such as the note added last, so that a chord built note by note in hold can be fixed.
// See docs/decisions/0029-undo-in-an-open-chord.md and docs/decisions/0058-undo-steps-in-an-open-chord.md.
void Editor::undo()
{
    if (openChord && openChord->canUndoStep()) {
        openChord->undoStep(*this);
        trace("Undo a step", *openChord);
        notify();
        return;
    }
    if (openChord) {
        cancelChord();
        return;
    }
    if (!canUndo()) {
        return;
    }

    endJoining();
    auto command = undoStack.top();
    undoStack.pop();
    command->undo(*this);
    trace("Undo", *command);
    redoStack.push(command);

    notify();
}

void Editor::redo()
{
    if (!canRedo()) {
        return;
    }

    endJoining();
    auto command = redoStack.top();
    redoStack.pop();
    command->redo(*this);
    trace("Redo", *command);
    undoStack.push(command);

    notify();
}

void Editor::select(ID targetID)
{
    endJoining();
    if (selectedIDs.contains(targetID)) {
        return;
    }
    selectedIDs = {targetID};
    notify();
}

void Editor::deselect()
{
    endJoining();
    selectedIDs = {};
    notify();
}

std::optional<ID> Editor::beginChord(int semitones)
{
    auto command = std::make_shared<ChordCommand>(*this, semitones);
    if (command->refusal()) {
        notice = command->refusal();
        return std::nullopt;
    }
    openChord = command;
    execute(openChord);
    return openChord->firstNoteID();
}

ID Editor::addToChord(int semitones)
{
    auto id = openChord->addNote(*this, semitones);
    trace("Add a note", *openChord);
    notify();
    return id;
}

std::optional<ID> Editor::beginFretChord(int fret)
{
    auto command = std::make_shared<ChordCommand>(*this, TabPosition{cursorString(), fret});
    if (command->refusal()) {
        notice = command->refusal();
        return std::nullopt;
    }
    openChord = command;
    execute(openChord);
    return openChord->firstNoteID();
}

ID Editor::addFretToChord(int fret)
{
    auto id = openChord->addNote(*this, TabPosition{cursorString(), fret});
    trace("Add a note", *openChord);
    notify();
    return id;
}

void Editor::finishChord()
{
    openChord->finish(*this);
    trace("Finish", *openChord);
    openChord.reset();
    notify();
}

void Editor::cancelChord()
{
    // The open chord is the last command: what changes it stays inside it.
    openChord->undo(*this);
    trace("Cancel", *openChord);
    undoStack.pop();
    openChord.reset();
    notify();
}

void Editor::toggleHold()
{
    hold = !hold;
    notify();
}

void Editor::toggleSlur()
{
    slur = !slur;
    notify();
}

void Editor::rest()
{
    auto command = std::make_shared<RestCommand>(*this);
    if (command->refusal()) {
        notice = command->refusal();
        return;
    }
    execute(command);
}

void Editor::tie()
{
    auto before = chordBeforeCursor();
    if (!before) {
        return;
    }
    // Tied notes are one event, so the chord before becomes longer.
    // Only across the edge of a tuplet is a new chord entered and tied to it.
    if (auto entry = entryAtCursor(*this); canExtend(*cursorVoice(), *before, cursor.time, entry)) {
        execute(std::make_shared<ExtendCommand>(*this, before, entry));
        return;
    }
    auto command = std::make_shared<ChordCommand>(*this, *before);
    if (command->refusal()) {
        notice = command->refusal();
        return;
    }
    openChord = command;
    execute(openChord);
    finishChord();
}

void Editor::note(int semitones)
{
    if (beginChord(semitones)) {
        finishChord();
    }
}

void Editor::noteValue(NoteValue noteValue, std::optional<TupletRatio> tuplet)
{
    selectedNoteValue = noteValue;
    selectedTuplet = tuplet;
    notify();
}

int Editor::octave() const
{
    auto staff = cursorStaff();
    if (auto it = octaves.find(staff->id); it != octaves.end()) {
        return it->second;
    }

    switch (ContextResolver(*document).clefAt(*staff, cursor.time).sign) {
    case ClefSign::G:
    case ClefSign::C:
    case ClefSign::P:
        return 4;
    case ClefSign::F:
        return 3;
    }
    throw std::logic_error("Unknown ClefSign");
}

void Editor::moveCursorByEvent(int direction)
{
    auto end = endTime();
    std::set<Fraction> stops = {Fraction::zero(), end};

    auto &events = cursorVoice()->events;
    for (auto &[time, event] : events) {
        stops.insert(time);
        stops.insert(time + event->duration);
    }

    // The cursor stops at each rest that the layout draws in a gap, so that it can be taken out.
    for (auto &rest : drawnRests()) {
        stops.insert(rest.time);
    }

    auto &timeTable = document->timeTable;
    for (int measure = 2; timeTable.timeForMeasure(measure) < end; ++measure) {
        auto barline = timeTable.timeForMeasure(measure);
        auto after = events.lower_bound(barline);
        auto inEvent = after != events.begin() && barline < std::prev(after)->first + std::prev(after)->second->duration;
        if (!inEvent) {
            stops.insert(barline);
        }
    }

    if (0 < direction) {
        if (auto it = stops.upper_bound(cursor.time); it != stops.end()) {
            cursor.time = *it;
        }
    }
    else if (auto it = stops.lower_bound(cursor.time); it != stops.begin()) {
        cursor.time = *std::prev(it);
    }
    notify();
}

void Editor::moveCursorByMeasure(int direction)
{
    auto &timeTable = document->timeTable;
    auto measure = timeTable.measureForTime(cursor.time);
    auto start = timeTable.timeForMeasure(measure);

    if (0 < direction) {
        cursor.time = std::min(timeTable.timeForMeasure(measure + 1), endTime());
    }
    else {
        cursor.time = start < cursor.time ? start : timeTable.timeForMeasure(measure - 1);
    }
    notify();
}

void Editor::moveCursorToMeasure(int measureNumber)
{
    cursor.time = std::min(document->timeTable.timeForMeasure(std::max(measureNumber, 1)), endTime());
    notify();
}

void Editor::moveCursorToRow(int direction)
{
    std::vector<std::tuple<int, int, StaffRow>> places;
    for (auto [partIndex, part] : util::enumerate(document->parts)) {
        for (auto [staffIndex, staff] : util::enumerate(part->staffs)) {
            for (auto row : rowsOf(*staff)) {
                places.emplace_back(static_cast<int>(partIndex), static_cast<int>(staffIndex), row);
            }
        }
    }

    auto it = std::ranges::find(places, std::tuple(cursor.part, cursor.staff, cursorRow()));
    auto index = std::clamp(static_cast<int>(it - places.begin()) + direction, 0, static_cast<int>(places.size()) - 1);
    std::tie(cursor.part, cursor.staff, cursor.row) = places[index];
    notify();
}

void Editor::moveCursorToVoice(int direction)
{
    cursor.voice = (cursor.voice + direction + VoiceCount) % VoiceCount;
    notify();
}

void Editor::moveCursorToString(int direction)
{
    auto stringCount = static_cast<int>(document->parts.at(cursor.part)->tuning.size());
    cursor.string = std::clamp(cursorString() + direction, 1, std::max(stringCount, 1));
    notify();
}

void Editor::deleteBefore()
{
    auto &events = cursorVoice()->events;
    auto it = events.lower_bound(cursor.time);
    if (it != events.begin()) {
        auto &event = std::prev(it)->second;
        if (cursor.time <= event->time + event->duration) {
            execute(std::make_shared<DeleteEventCommand>(*this, event));
            return;
        }
    }

    auto rests = drawnRests();
    auto rest = std::ranges::find_if(rests, [&](auto &piece) { return piece.time + piece.duration.time == cursor.time; });
    if (rest != rests.end()) {
        removeRest(*rest);
    }
}

void Editor::deleteAfter()
{
    auto &events = cursorVoice()->events;
    auto it = events.lower_bound(cursor.time);
    if (it != events.end() && it->first == cursor.time) {
        execute(std::make_shared<DeleteEventCommand>(*this, it->second));
        return;
    }
    // The cursor can stop inside an event at the start of a measure.
    if (it != events.begin()) {
        auto &event = std::prev(it)->second;
        if (cursor.time < event->time + event->duration) {
            execute(std::make_shared<DeleteEventCommand>(*this, event));
            return;
        }
    }

    auto rests = drawnRests();
    auto rest = std::ranges::find_if(rests, [&](auto &piece) { return piece.time == cursor.time; });
    if (rest != rests.end()) {
        removeRest(*rest);
    }
}

std::vector<SpelledPiece> Editor::drawnRests() const
{
    std::vector<SpelledPiece> rests;
    // The first voice is drawn in every measure, as in LayoutPlan.
    for (auto &[_, pieces] : spellVoice(document->timeTable, *cursorVoice(), document->measureCount(), cursor.voice == 0)) {
        std::ranges::copy_if(pieces, std::back_inserter(rests), [](auto &piece) { return !piece.noteEvent; });
    }
    return rests;
}

void Editor::removeRest(const SpelledPiece &rest)
{
    auto voice = cursorVoice();

    // A rest in a tuplet keeps its place, as a deleted note does, unless the tuplet has nothing else.
    if (auto tuplet = voice->tupletAt(rest.time)) {
        auto first = voice->events.lower_bound(tuplet->time);
        if (first == voice->events.end() || tuplet->end() <= first->first) {
            execute(std::make_shared<RemoveTimeCommand>(*this, tuplet->time, tuplet->duration, tuplet));
        }
        else {
            cursor.time = rest.time;
            notify();
        }
        return;
    }

    auto end = rest.time + rest.duration.time;
    auto hasLaterEvents = voice->events.lower_bound(end) != voice->events.end();
    if (!hasLaterEvents) {
        cursor.time = rest.time;
        notify();
        return;
    }
    execute(std::make_shared<RemoveTimeCommand>(*this, rest.time, rest.duration.time));
}

void Editor::moveOctave(int delta)
{
    octaves[cursorStaff()->id] = std::clamp(octave() + delta, MinOctave, MaxOctave);
    notify();
}

void Editor::movePitch(int delta, PitchStep step)
{
    std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches;
    for (auto &note : pitchTargets()) {
        newPitches.push_back({note, movedPitch(*document, *note, delta, step)});
    }

    if (!newPitches.empty()) {
        changePitches(std::move(newPitches), lastPitchMove);
    }
}

void Editor::respell(Spelling spelling)
{
    std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches;
    for (auto &note : pitchTargets()) {
        // A tie joins notes of the same spelling, so the notes tied to this one change with it.
        auto tied = tiedNotes(*note->parent.lock()->parent.lock(), note);
        auto pitch = respelledPitch(*document, *tied.front(), spelling);
        for (auto &tiedNote : tied) {
            newPitches.push_back({tiedNote, pitch});
        }
    }

    auto changes = std::ranges::any_of(newPitches, [](auto &pair) { return pair.first->pitch != pair.second; });
    if (changes) {
        changePitches(std::move(newPitches), lastRespelling);
    }
}

void Editor::moveNoteToString(int direction)
{
    auto chord = stringMoveChord();
    if (!chord) {
        return;
    }
    auto string = cursorString();
    auto onString = [&](int string) {
        return std::ranges::find_if(chord->notes, [&](auto &note) { return note->tab && note->tab->string == string; });
    };
    auto it = onString(string);
    if (it == chord->notes.end()) {
        notice = std::format("No note on string {}", string);
        notify();
        return;
    }
    auto note = *it;

    auto &tuning = document->parts.at(cursor.part)->tuning;
    std::optional<TabPosition> tab;
    for (auto other = string + direction; 1 <= other && other <= static_cast<int>(tuning.size()) && !tab; other += direction) {
        if (onString(other) == chord->notes.end()) {
            tab = tabPositionOn(tuning, other, note->pitch);
        }
    }
    if (!tab) {
        notice = std::format("No string {} plays the note", direction < 0 ? "above" : "below");
        notify();
        return;
    }

    if (openChord) {
        openChord->moveNoteToString(*this, note, *tab);
        trace("Move a note to a string", *openChord);
    }
    else if (lastStringMove && lastStringMove->changesSameNote(note)) {
        lastStringMove->changeAgain(*this, *tab);
        trace("Join", *lastStringMove);
    }
    else {
        auto command = std::make_shared<TabPositionCommand>(*this, note, *tab);
        execute(command);
        lastStringMove = command;
    }
    cursor.string = tab->string;
    notify();
}

void Editor::cycleNotation()
{
    auto staff = cursorStaff();
    auto next = [&] {
        switch (staff->notation) {
        case StaffNotation::Standard:
            return StaffNotation::Both;
        case StaffNotation::Both:
            return StaffNotation::Tab;
        case StaffNotation::Tab:
            return StaffNotation::Standard;
        }
        throw std::logic_error("Unknown StaffNotation");
    }();
    execute(std::make_shared<NotationCommand>(staff, next));
}

void Editor::setTimeSignature(int count, int unit)
{
    auto &timeTable = document->timeTable;
    auto time = timeTable.timeForMeasure(timeTable.measureForTime(cursor.time));
    auto sameAs = [&](const std::shared_ptr<TimeSignature> &timeSignature) {
        return timeSignature && timeSignature->count == count && timeSignature->unit == unit;
    };

    auto &timeSignatures = timeTable.timeSignatures;
    auto before = timeSignatures.lower_bound(time);
    auto inEffect = before != timeSignatures.begin() && sameAs(std::prev(before)->second);
    auto there = timeSignatures.contains(time) ? timeSignatures.at(time) : nullptr;
    if (inEffect ? !there : sameAs(there)) {
        return;
    }
    auto timeSignature = inEffect ? nullptr : std::make_shared<TimeSignature>(ID::generate(), time, int16_t(count), int16_t(unit));
    execute(std::make_shared<TimeSignatureCommand>(time, timeSignature));
}

void Editor::setKeySignature(int fifths)
{
    auto &timeTable = document->timeTable;
    auto time = timeTable.timeForMeasure(timeTable.measureForTime(cursor.time));

    // Before the first key signature, the key is C major, as ContextResolver gives it.
    auto inEffect = ContextResolver(*document).fifthsBefore(time) == fifths;
    auto there = document->keySignatures.contains(time) ? document->keySignatures.at(time) : nullptr;
    if (inEffect ? !there : there && there->fifths == fifths) {
        return;
    }
    auto keySignature = inEffect ? nullptr : std::make_shared<KeySignature>(ID::generate(), time, int16_t(fifths));
    execute(std::make_shared<KeySignatureCommand>(*this, time, keySignature));
}

void Editor::setClef(ClefSign sign, int staffPosition)
{
    auto staff = cursorStaff();
    auto time = cursor.time;
    auto sameAs = [&](const std::shared_ptr<ClefEvent> &clefEvent) {
        return clefEvent && clefEvent->sign == sign && clefEvent->staffPosition == staffPosition;
    };

    // At the start of the piece, nothing is in effect before.
    // After it, with no clef before, the one that ContextResolver gives is.
    auto &clefEvents = staff->clefEvents;
    auto inEffect = false;
    if (Fraction::zero() < time) {
        auto before = clefEvents.lower_bound(time);
        auto clefEvent = before == clefEvents.begin() ? ContextResolver(*document).clefAt(*staff, Fraction::zero()) : *std::prev(before)->second;
        inEffect = clefEvent.sign == sign && clefEvent.staffPosition == staffPosition;
    }
    auto there = clefEvents.contains(time) ? clefEvents.at(time) : nullptr;
    if (inEffect ? !there : sameAs(there)) {
        return;
    }
    auto clefEvent = inEffect ? nullptr : std::make_shared<ClefEvent>(ClefEvent{.id = ID::generate(), .time = time, .sign = sign, .staffPosition = staffPosition});
    execute(std::make_shared<ClefCommand>(staff, time, clefEvent));
}

void Editor::setBarline(BarlineType barline)
{
    // The barline at the cursor at the start of a measure, or else the one at the end of its measure.
    // It is stored at the start of the measure that it ends.
    auto &timeTable = document->timeTable;
    auto measureNumber = timeTable.measureForTime(cursor.time);
    if (Fraction::zero() < cursor.time && timeTable.timeInMeasure(cursor.time) == Fraction::zero()) {
        --measureNumber;
    }
    auto time = timeTable.timeForMeasure(measureNumber);

    // Without one in the document, the layout draws a regular barline.
    auto inEffect = barline == BarlineType::regular;
    auto there = document->barlines.contains(time) ? document->barlines.at(time) : nullptr;
    if (inEffect ? !there : there && there->barline == barline) {
        return;
    }
    auto newBarline = inEffect ? nullptr : std::make_shared<Barline>(ID::generate(), time, barline);
    execute(std::make_shared<BarlineCommand>(*this, time, newBarline));
}

void Editor::addPart(const Instrument &instrument, int direction)
{
    execute(std::make_shared<AddPartCommand>(*this, instrument, 0 < direction ? cursor.part + 1 : cursor.part));
}

std::expected<void, std::string> Editor::removePart()
{
    if (document->parts.size() == 1) {
        return std::unexpected("the last part cannot be removed");
    }
    execute(std::make_shared<RemovePartCommand>(*this));
    return {};
}

void Editor::movePart(int direction)
{
    auto index = cursor.part + direction;
    if (0 <= index && index < std::ssize(document->parts)) {
        execute(std::make_shared<MovePartCommand>(*this, index));
    }
}

std::expected<void, std::string> Editor::setInstrument(const Instrument &instrument)
{
    auto part = document->parts.at(cursor.part);
    auto hasNotes = [](const std::shared_ptr<Staff> &staff) {
        return std::ranges::any_of(staff->voices, [](auto &voice) { return !voice->events.empty(); });
    };
    if (std::ranges::any_of(part->staffs | std::views::drop(instrument.clefs.size()), hasNotes)) {
        return std::unexpected("a staff that would be removed has notes");
    }
    if (isInstrument(*part, instrument)) {
        return {};
    }
    execute(std::make_shared<InstrumentCommand>(*this, part, instrument));
    return {};
}

// Holding Up or Down repeats the move, and one undo should take back all of it.
void Editor::changePitches(std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches, std::shared_ptr<PitchCommand> &last)
{
    if (last && last->changesSameNotes(newPitches)) {
        last->changeAgain(*this, std::move(newPitches));
        trace("Join", *last);
        notify();
        return;
    }

    auto command = std::make_shared<PitchCommand>(std::move(newPitches));
    execute(command);
    last = command;
}

void Editor::endJoining()
{
    lastPitchMove.reset();
    lastRespelling.reset();
    lastStringMove.reset();
}

void Editor::moveChordNotes(const std::vector<ID> &noteIDs, int delta, PitchStep step)
{
    openChord->changePitches(*this, noteIDs, [&](const Note &note) { return movedPitch(*document, note, delta, step); });
    trace("Move notes", *openChord);
    notify();
}

void Editor::respellChordNotes(const std::vector<ID> &noteIDs, Spelling spelling)
{
    openChord->changePitches(*this, noteIDs, [&](const Note &note) { return respelledPitch(*document, note, spelling); });
    trace("Respell notes", *openChord);
    notify();
}

std::vector<std::shared_ptr<Note>> Editor::pitchTargets() const
{
    std::vector<std::shared_ptr<Note>> notes;

    if (!selectedIDs.empty()) {
        for (auto &part : document->parts) {
            for (auto &staff : part->staffs) {
                for (auto &voice : staff->voices) {
                    for (auto &[time, event] : voice->events) {
                        if (!event->is<NoteEvent>()) {
                            continue;
                        }
                        auto eventSelected = selectedIDs.contains(event->id);
                        for (auto &note : event->as<NoteEvent>().notes) {
                            if (eventSelected || selectedIDs.contains(note->id)) {
                                notes.push_back(note);
                            }
                        }
                    }
                }
            }
        }
        return notes;
    }

    if (auto chord = chordBeforeCursor()) {
        notes = chord->notes;
    }
    return notes;
}

Fraction Editor::endTime() const
{
    auto end = document->timeTable.timeForMeasure(document->measureCount() + 1);
    for (auto &part : document->parts) {
        for (auto &staff : part->staffs) {
            for (auto &voice : staff->voices) {
                if (!voice->events.empty()) {
                    auto &last = voice->events.rbegin()->second;
                    end = std::max(end, last->time + last->duration);
                }
            }
        }
    }
    return end;
}

std::shared_ptr<NoteEvent> Editor::stringMoveChord() const
{
    return openChord ? openChord->chord() : chordBeforeCursor();
}

std::shared_ptr<NoteEvent> Editor::chordBeforeCursor() const
{
    auto voice = cursorVoice();
    auto it = voice->events.lower_bound(cursor.time);
    if (it == voice->events.begin()) {
        return nullptr;
    }
    // A chord before a rest is not the chord before the cursor.
    auto &event = std::prev(it)->second;
    if (!event->is<NoteEvent>() || event->time + event->duration != cursor.time) {
        return nullptr;
    }
    return std::static_pointer_cast<NoteEvent>(event);
}
