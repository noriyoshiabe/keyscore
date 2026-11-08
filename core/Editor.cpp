#include "Editor.h"

#include "Command.h"
#include "ContextResolver.h"
#include "Document.h"
#include "PitchSpelling.h"
#include "Type.h"
#include "Util.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <memory>
#include <optional>
#include <set>
#include <stack>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <vector>

namespace {

// C0 to B8 is wider than the range of any instrument.
constexpr int MinOctave = 0;
constexpr int MaxOctave = 8;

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
    lastPitchMove.reset();
    redoStack = {};
    command->execute(*this);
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

void Editor::undo()
{
    if (openChord) {
        finishChord();
    }
    if (!canUndo()) {
        return;
    }

    lastPitchMove.reset();
    auto command = undoStack.top();
    undoStack.pop();
    command->undo(*this);
    redoStack.push(command);
    enteredChord.reset();

    notify();
}

void Editor::redo()
{
    if (!canRedo()) {
        return;
    }

    lastPitchMove.reset();
    auto command = redoStack.top();
    redoStack.pop();
    command->redo(*this);
    undoStack.push(command);

    notify();
}

void Editor::select(ID targetID)
{
    lastPitchMove.reset();
    if (selectedIDs.contains(targetID)) {
        return;
    }
    selectedIDs = {targetID};
    notify();
}

void Editor::deselect()
{
    lastPitchMove.reset();
    selectedIDs = {};
    notify();
}

std::optional<ID> Editor::beginChord(NoteStep step, std::optional<int> alter)
{
    auto command = std::make_shared<ChordCommand>(*this, step, alter);
    if (!command->fits()) {
        return std::nullopt;
    }
    openChord = command;
    execute(openChord);
    return openChord->firstNoteID();
}

ID Editor::addToChord(NoteStep step, std::optional<int> alter)
{
    auto id = openChord->addNote(*this, step, alter);
    notify();
    return id;
}

void Editor::finishChord()
{
    openChord->finish(*this);
    openChord.reset();
    notify();
}

void Editor::cancelChord()
{
    // The open chord is the last command: what changes it stays inside it.
    openChord->undo(*this);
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
    auto command = std::make_shared<ChordCommand>(*this);
    if (!command->fits()) {
        return;
    }
    openChord = command;
    execute(openChord);
    finishChord();
}

void Editor::tie()
{
    auto before = chordBeforeCursor();
    if (!before) {
        return;
    }
    auto command = std::make_shared<ChordCommand>(*this, *before);
    if (!command->fits()) {
        return;
    }
    openChord = command;
    execute(openChord);
    finishChord();
}

void Editor::note(NoteStep step, std::optional<int> alter)
{
    if (beginChord(step, alter)) {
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
        return 4;
    case ClefSign::F:
        return 3;
    }
    throw std::logic_error("Unknown ClefSign");
}

std::shared_ptr<NoteEvent> Editor::justEnteredChord() const
{
    if (enteredChord && enteredChord->cursor == cursor) {
        return enteredChord->noteEvent;
    }
    return nullptr;
}

void Editor::moveCursorByEvent(int direction)
{
    auto end = endTime();
    std::set<Fraction> stops = {Fraction::zero(), end};

    auto &events = cursorVoice()->events;
    for (auto &[time, event] : events) {
        stops.insert(time);
        stops.insert(time + event->duration.time);
    }

    auto &timeTable = document->timeTable;
    for (int measure = 2; timeTable.timeForMeasure(measure) < end; ++measure) {
        auto barline = timeTable.timeForMeasure(measure);
        auto after = events.lower_bound(barline);
        auto inEvent = after != events.begin() && barline < std::prev(after)->first + std::prev(after)->second->duration.time;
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

void Editor::moveCursorToStaff(int direction)
{
    std::vector<std::pair<int, int>> staves;
    for (auto [partIndex, part] : util::enumerate(document->parts)) {
        for (auto [staffIndex, staff] : util::enumerate(part->staffs)) {
            staves.push_back({static_cast<int>(partIndex), static_cast<int>(staffIndex)});
        }
    }

    auto it = std::ranges::find(staves, std::pair(cursor.part, cursor.staff));
    auto index = std::clamp(static_cast<int>(it - staves.begin()) + direction, 0, static_cast<int>(staves.size()) - 1);
    std::tie(cursor.part, cursor.staff) = staves[index];
    notify();
}

void Editor::moveCursorToVoice(int direction)
{
    cursor.voice = (cursor.voice + direction + VoiceCount) % VoiceCount;
    notify();
}

void Editor::deleteBefore()
{
    auto &events = cursorVoice()->events;
    auto it = events.lower_bound(cursor.time);
    if (it == events.begin()) {
        return;
    }
    auto &event = std::prev(it)->second;
    if (cursor.time <= event->time + event->duration.time) {
        execute(std::make_shared<DeleteEventCommand>(*this, event));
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
        if (cursor.time < event->time + event->duration.time) {
            execute(std::make_shared<DeleteEventCommand>(*this, event));
        }
    }
}

void Editor::moveOctave(int delta)
{
    auto newOctave = std::clamp(octave() + delta, MinOctave, MaxOctave);
    delta = newOctave - octave();
    octaves[cursorStaff()->id] = newOctave;

    // The notes of an open chord stay, so that a chord can span octaves: C, G, Shift+Up, C gives C4, G4 and C5.
    if (auto chord = justEnteredChord(); chord && !openChord && !chord->notes.empty() && delta != 0) {
        std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches;
        for (auto &note : chord->notes) {
            auto pitch = note->pitch;
            pitch.octave = static_cast<int16_t>(pitch.octave + delta);
            newPitches.push_back({note, pitch});
        }
        changePitches(std::move(newPitches));
        return;
    }
    notify();
}

void Editor::movePitch(int delta)
{
    std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches;
    for (auto &note : pitchTargets()) {
        newPitches.push_back({note, movedPitch(*document, *note, delta)});
    }

    if (!newPitches.empty()) {
        changePitches(std::move(newPitches));
    }
}

// Holding Up or Down repeats the move, and one undo should take back all of it.
void Editor::changePitches(std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches)
{
    if (lastPitchMove && lastPitchMove->changesSameNotes(newPitches)) {
        lastPitchMove->changeAgain(*this, std::move(newPitches));
        notify();
        return;
    }

    auto command = std::make_shared<PitchCommand>(std::move(newPitches));
    execute(command);
    lastPitchMove = command;
}

void Editor::moveChordNotes(const std::vector<ID> &noteIDs, int delta)
{
    openChord->moveNotes(*this, noteIDs, delta);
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
                    end = std::max(end, last->time + last->duration.time);
                }
            }
        }
    }
    return end;
}

std::shared_ptr<NoteEvent> Editor::chordBeforeCursor() const
{
    auto voice = cursorVoice();
    auto it = voice->events.lower_bound(cursor.time);
    if (it == voice->events.begin()) {
        return nullptr;
    }
    auto &event = std::prev(it)->second;
    if (!event->is<NoteEvent>() || event->as<NoteEvent>().notes.empty()) {
        return nullptr;
    }
    return std::static_pointer_cast<NoteEvent>(event);
}
