#include "Editor.h"

#include "Command.h"
#include "ContextResolver.h"
#include "Document.h"
#include "PitchSpelling.h"
#include "Type.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <memory>
#include <optional>
#include <stack>
#include <stdexcept>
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

    auto command = redoStack.top();
    redoStack.pop();
    command->redo(*this);
    undoStack.push(command);

    notify();
}

void Editor::select(ID targetID)
{
    if (selectedIDs.contains(targetID)) {
        return;
    }
    selectedIDs = {targetID};
    notify();
}

void Editor::deselect()
{
    selectedIDs = {};
    notify();
}

void Editor::beginChord(NoteStep step, std::optional<int> alter)
{
    openChord = std::make_shared<ChordCommand>(*this, step, alter);
    execute(openChord);
}

void Editor::addToChord(NoteStep step, std::optional<int> alter)
{
    openChord->addNote(*this, step, alter);
    notify();
}

void Editor::finishChord()
{
    openChord->finish(*this);
    openChord.reset();
    notify();
}

void Editor::note(NoteStep step, std::optional<int> alter)
{
    beginChord(step, alter);
    finishChord();
}

void Editor::noteValue(NoteValue noteValue)
{
    selectedNoteValue = noteValue;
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

void Editor::moveOctave(int delta)
{
    auto newOctave = std::clamp(octave() + delta, MinOctave, MaxOctave);
    delta = newOctave - octave();
    octaves[cursorStaff()->id] = newOctave;

    if (openChord) {
        openChord->moveOctave(*this, delta);
        notify();
        return;
    }
    if (auto chord = justEnteredChord(); chord && delta != 0) {
        std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches;
        for (auto &note : chord->notes) {
            auto pitch = note->pitch;
            pitch.octave = static_cast<int16_t>(pitch.octave + delta);
            newPitches.push_back({note, pitch});
        }
        execute(std::make_shared<PitchCommand>(std::move(newPitches)));
        return;
    }
    notify();
}

void Editor::movePitch(int delta)
{
    auto resolver = ContextResolver(*document);

    std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches;
    for (auto &note : pitchTargets()) {
        auto noteEvent = note->parent.lock();
        auto voice = noteEvent ? noteEvent->parent.lock() : nullptr;
        auto staff = voice ? voice->parent.lock() : nullptr;
        if (!staff) {
            throw std::logic_error("The note is not in a staff.");
        }

        auto alterInEffect = [&](NoteStep step, int octave) {
            return resolver.alterAt(*staff, noteEvent->time, step, octave);
        };
        newPitches.push_back({note, spellPitch(semitones(note->pitch) + delta, delta < 0 ? -1 : 1, alterInEffect)});
    }

    if (!newPitches.empty()) {
        execute(std::make_shared<PitchCommand>(std::move(newPitches)));
    }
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

    auto voice = cursorVoice();
    auto it = voice->events.lower_bound(cursor.time);
    if (it != voice->events.begin()) {
        auto &event = std::prev(it)->second;
        if (event->is<NoteEvent>()) {
            notes = event->as<NoteEvent>().notes;
        }
    }
    return notes;
}
