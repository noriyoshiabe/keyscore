#include "State.h"

#include "Document.h"
#include "Editor.h"
#include "Event.h"
#include "Instrument.h"
#include "NoteValueInput.h"
#include "PitchSpelling.h"
#include "StructureInput.h"
#include "Type.h"

#include <algorithm>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

// The number of semitones from C0 that a note key plays in the octave of the staff.
int pitchOf(KeyPlace place, const Editor &editor)
{
    return editor.octave() * 12 + static_cast<int>(place);
}

}

std::shared_ptr<State> State::undo()
{
    editor->undo();
    return nullptr;
}

std::shared_ptr<State> State::redo()
{
    editor->redo();
    return nullptr;
}

std::shared_ptr<State> State::select(ID id)
{
    editor->select(id);
    return nullptr;
}

std::shared_ptr<State> State::deselect()
{
    editor->deselect();
    return nullptr;
}

std::shared_ptr<State> State::moveCursorByEvent(int direction)
{
    editor->moveCursorByEvent(direction);
    return nullptr;
}

std::shared_ptr<State> State::moveCursorByMeasure(int direction)
{
    editor->moveCursorByMeasure(direction);
    return nullptr;
}

std::shared_ptr<State> State::moveCursorToMeasure(int measureNumber)
{
    editor->moveCursorToMeasure(measureNumber);
    return nullptr;
}

std::shared_ptr<State> State::moveCursorToRow(int direction)
{
    editor->moveCursorToRow(direction);
    return nullptr;
}

std::shared_ptr<State> State::moveCursorToVoice(int direction)
{
    editor->moveCursorToVoice(direction);
    return nullptr;
}

std::shared_ptr<State> State::moveCursorToString(int direction)
{
    editor->moveCursorToString(direction);
    return nullptr;
}

std::shared_ptr<State> State::moveNoteToString(int direction)
{
    editor->moveNoteToString(direction);
    return nullptr;
}

std::shared_ptr<State> State::moveOctave(int delta)
{
    editor->moveOctave(delta);
    return nullptr;
}

std::shared_ptr<State> State::movePitch(int delta, PitchStep step)
{
    editor->movePitch(delta, step);
    return nullptr;
}

std::shared_ptr<State> State::respell(Spelling spelling)
{
    editor->respell(spelling);
    return nullptr;
}

std::shared_ptr<State> State::toggleHold()
{
    editor->toggleHold();
    return nullptr;
}

std::shared_ptr<State> State::toggleSlur()
{
    editor->toggleSlur();
    return nullptr;
}

std::shared_ptr<State> State::cycleNotation()
{
    editor->cycleNotation();
    return nullptr;
}

std::shared_ptr<State> State::movePart(int direction)
{
    editor->movePart(direction);
    return nullptr;
}

std::shared_ptr<State> State::openField(StructureField field)
{
    auto next = makeNext<FieldState>();
    next->field = field;
    return next;
}

std::shared_ptr<State> State::fret(int fret)
{
    return nullptr;
}

std::shared_ptr<State> State::startNoteValue()
{
    return nullptr;
}

std::shared_ptr<State> State::deleteForward()
{
    editor->deleteAfter();
    return nullptr;
}

std::shared_ptr<State> State::noteUp(KeyPlace place)
{
    return nullptr;
}

std::shared_ptr<State> State::finishChord()
{
    return nullptr;
}

std::shared_ptr<State> NormalState::note(KeyPlace place)
{
    auto id = editor->beginChord(pitchOf(place, *editor));
    if (!id) {
        return nullptr;
    }
    auto next = makeNext<ChordState>();
    next->pressedNotes = {{place, *id}};
    next->lastNote = *id;
    return next;
}

std::shared_ptr<State> NormalState::fret(int fret)
{
    auto id = editor->beginFretChord(fret);
    if (!id) {
        return nullptr;
    }
    if (!editor->hold) {
        editor->finishChord();
        return nullptr;
    }
    auto next = makeNext<ChordState>();
    next->lastNote = *id;
    return next;
}

std::shared_ptr<State> NormalState::rest()
{
    editor->rest();
    return nullptr;
}

std::shared_ptr<State> NormalState::tie()
{
    editor->tie();
    return nullptr;
}

std::shared_ptr<State> NormalState::startNoteValue()
{
    return makeNext<NoteValueState>();
}

std::shared_ptr<State> NormalState::typeNoteValue(char key)
{
    auto next = makeNext<NoteValueState>();
    next->keys = key;
    return next;
}

std::shared_ptr<State> NormalState::confirm()
{
    return nullptr;
}

std::shared_ptr<State> NormalState::cancel()
{
    editor->deselect();
    return nullptr;
}

std::shared_ptr<State> NormalState::backspace()
{
    editor->deleteBefore();
    return nullptr;
}

std::shared_ptr<State> ChordState::undo()
{
    editor->undo();
    if (!editor->openChord) {
        return makeNext<NormalState>();
    }

    lastNote = editor->openChord->lastNoteID();
    // A note taken out no longer counts as pressed.
    auto &notes = editor->openChord->chord()->notes;
    std::erase_if(pressedNotes, [&](auto &pair) {
        return std::ranges::none_of(notes, [&](auto &note) { return note->id == pair.second; });
    });
    return finishIfReleased();
}

std::shared_ptr<State> ChordState::redo()
{
    return nullptr;
}

std::vector<ID> ChordState::changedNotes() const
{
    if (pressedNotes.empty()) {
        return {lastNote};
    }
    std::vector<ID> noteIDs;
    for (auto &[place, id] : pressedNotes) {
        noteIDs.push_back(id);
    }
    return noteIDs;
}

std::shared_ptr<State> ChordState::movePitch(int delta, PitchStep step)
{
    editor->moveChordNotes(changedNotes(), delta, step);
    return nullptr;
}

std::shared_ptr<State> ChordState::respell(Spelling spelling)
{
    editor->respellChordNotes(changedNotes(), spelling);
    return nullptr;
}

std::shared_ptr<State> ChordState::note(KeyPlace place)
{
    lastNote = editor->addToChord(pitchOf(place, *editor));
    pressedNotes[place] = lastNote;
    return nullptr;
}

std::shared_ptr<State> ChordState::fret(int fret)
{
    lastNote = editor->addFretToChord(fret);
    return nullptr;
}

std::shared_ptr<State> ChordState::rest()
{
    editor->finishChord();
    editor->rest();
    return makeNext<NormalState>();
}

std::shared_ptr<State> ChordState::tie()
{
    editor->finishChord();
    editor->tie();
    return makeNext<NormalState>();
}

std::shared_ptr<State> ChordState::typeNoteValue(char key)
{
    return nullptr;
}

std::shared_ptr<State> ChordState::moveCursorByEvent(int direction)
{
    return nullptr;
}

std::shared_ptr<State> ChordState::moveCursorByMeasure(int direction)
{
    return nullptr;
}

std::shared_ptr<State> ChordState::moveCursorToMeasure(int measureNumber)
{
    return nullptr;
}

std::shared_ptr<State> ChordState::moveCursorToRow(int direction)
{
    return nullptr;
}

std::shared_ptr<State> ChordState::moveCursorToVoice(int direction)
{
    return nullptr;
}

std::shared_ptr<State> ChordState::cycleNotation()
{
    editor->finishChord();
    editor->cycleNotation();
    return makeNext<NormalState>();
}

std::shared_ptr<State> ChordState::movePart(int direction)
{
    editor->finishChord();
    editor->movePart(direction);
    return makeNext<NormalState>();
}

std::shared_ptr<State> ChordState::openField(StructureField field)
{
    editor->finishChord();
    return State::openField(field);
}

std::shared_ptr<State> ChordState::toggleHold()
{
    editor->toggleHold();
    return finishIfReleased();
}

std::shared_ptr<State> ChordState::confirm()
{
    if (!editor->hold) {
        return nullptr;
    }
    editor->finishChord();
    return makeNext<NormalState>();
}

std::shared_ptr<State> ChordState::cancel()
{
    if (!editor->hold) {
        return nullptr;
    }
    editor->cancelChord();
    return makeNext<NormalState>();
}

std::shared_ptr<State> ChordState::backspace()
{
    return nullptr;
}

std::shared_ptr<State> ChordState::deleteForward()
{
    return nullptr;
}

std::shared_ptr<State> ChordState::noteUp(KeyPlace place)
{
    if (pressedNotes.erase(place) == 0) {
        return nullptr;
    }
    return finishIfReleased();
}

std::shared_ptr<State> ChordState::finishChord()
{
    editor->finishChord();
    return makeNext<NormalState>();
}

std::shared_ptr<State> ChordState::finishIfReleased()
{
    if (!pressedNotes.empty() || editor->hold) {
        return nullptr;
    }
    editor->finishChord();
    return makeNext<NormalState>();
}

std::shared_ptr<State> NoteValueState::note(KeyPlace place)
{
    if (!confirmNoteValue()) {
        return nullptr;
    }
    auto normal = makeNext<NormalState>();
    auto next = normal->note(place);
    return next ? next : normal;
}

std::shared_ptr<State> NoteValueState::rest()
{
    if (!confirmNoteValue()) {
        return nullptr;
    }
    auto normal = makeNext<NormalState>();
    normal->rest();
    return normal;
}

std::shared_ptr<State> NoteValueState::tie()
{
    if (!confirmNoteValue()) {
        return nullptr;
    }
    auto normal = makeNext<NormalState>();
    normal->tie();
    return normal;
}

std::shared_ptr<State> NoteValueState::typeNoteValue(char key)
{
    keys += key;
    error.reset();
    return nullptr;
}

std::shared_ptr<State> NoteValueState::confirm()
{
    return confirmNoteValue() ? makeNext<NormalState>() : nullptr;
}

std::shared_ptr<State> NoteValueState::cancel()
{
    return makeNext<NormalState>();
}

std::shared_ptr<State> NoteValueState::backspace()
{
    if (keys.empty()) {
        return makeNext<NormalState>();
    }
    keys.pop_back();
    error.reset();
    return keys.empty() ? makeNext<NormalState>() : nullptr;
}

bool NoteValueState::confirmNoteValue()
{
    if (keys.empty()) {
        error = "no note value is typed";
        return false;
    }
    auto noteValue = parseNoteValue(keys);
    if (!noteValue) {
        error = noteValue.error();
        return false;
    }
    editor->noteValue(noteValue->value, noteValue->tuplet);
    return true;
}

std::shared_ptr<State> FieldState::typeKey(char key)
{
    keys += key;
    error.reset();
    return nullptr;
}

std::shared_ptr<State> FieldState::note(KeyPlace place)
{
    return nullptr;
}

std::shared_ptr<State> FieldState::rest()
{
    return nullptr;
}

std::shared_ptr<State> FieldState::tie()
{
    return nullptr;
}

std::shared_ptr<State> FieldState::typeNoteValue(char key)
{
    return nullptr;
}

std::shared_ptr<State> FieldState::confirm()
{
    return confirmField() ? makeNext<NormalState>() : nullptr;
}

std::shared_ptr<State> FieldState::cancel()
{
    return makeNext<NormalState>();
}

std::shared_ptr<State> FieldState::backspace()
{
    if (!keys.empty()) {
        keys.pop_back();
    }
    error.reset();
    return nullptr;
}

bool FieldState::confirmField()
{
    if (keys.empty()) {
        error = "nothing is typed";
        return false;
    }

    std::optional<std::string> failure;
    switch (field) {
    case StructureField::TimeSignature:
        if (auto timeSignature = parseTimeSignature(keys)) {
            editor->setTimeSignature(timeSignature->count, timeSignature->unit);
        }
        else {
            failure = timeSignature.error();
        }
        break;
    case StructureField::KeySignature:
        if (auto fifths = parseKeySignature(keys)) {
            editor->setKeySignature(*fifths);
        }
        else {
            failure = fifths.error();
        }
        break;
    case StructureField::Clef:
        if (auto clef = parseClef(keys)) {
            editor->setClef(clef->sign, clef->staffPosition);
        }
        else {
            failure = clef.error();
        }
        break;
    case StructureField::Barline:
        if (auto barline = parseBarline(keys)) {
            editor->setBarline(*barline);
        }
        else {
            failure = barline.error();
        }
        break;
    case StructureField::PartBelow:
    case StructureField::PartAbove:
        if (auto result = confirmPart(field == StructureField::PartBelow ? 1 : -1); !result) {
            failure = result.error();
        }
        break;
    case StructureField::Instrument:
        {
            auto result = parseInstrument(keys).and_then([&](const Instrument &instrument) { return editor->setInstrument(instrument); });
            if (!result) {
                failure = result.error();
            }
            break;
        }
    }
    error = failure;
    return !failure;
}

// `-` removes the part of the cursor, and an instrument adds a part next to it.
std::expected<void, std::string> FieldState::confirmPart(int direction)
{
    if (keys == "-") {
        return editor->removePart();
    }
    return parseInstrument(keys).transform([&](const Instrument &instrument) { editor->addPart(instrument, direction); });
}
