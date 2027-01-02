#pragma once

#include "Editor.h"
#include "Event.h"
#include "PitchSpelling.h"
#include "StructureInput.h"
#include "Type.h"
#include "Util.h"

#include <expected>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// What an action means in the current mode of input.
// Each method returns the next state, or nullptr to stay.
// The base class does what every state does, and the states override what differs.
class State : public util::typecast {
public:
    virtual ~State() = default;

    std::shared_ptr<Editor> editor;

    virtual void entry() {}
    virtual void exit() {}

    virtual std::shared_ptr<State> undo();
    virtual std::shared_ptr<State> redo();

    virtual std::shared_ptr<State> select(ID id);
    virtual std::shared_ptr<State> deselect();

    virtual std::shared_ptr<State> moveCursorByEvent(int direction);
    virtual std::shared_ptr<State> moveCursorByMeasure(int direction);
    virtual std::shared_ptr<State> moveCursorToMeasure(int measureNumber);
    virtual std::shared_ptr<State> moveCursorToRow(int direction);
    virtual std::shared_ptr<State> moveCursorToVoice(int direction);
    virtual std::shared_ptr<State> moveCursorToString(int direction);
    virtual std::shared_ptr<State> moveOctave(int delta);
    virtual std::shared_ptr<State> moveNoteToString(int direction);
    virtual std::shared_ptr<State> movePitch(int delta, PitchStep step);
    virtual std::shared_ptr<State> respell(Spelling spelling);
    virtual std::shared_ptr<State> toggleHold();
    virtual std::shared_ptr<State> toggleSlur();
    virtual std::shared_ptr<State> cycleNotation();
    virtual std::shared_ptr<State> movePart(int direction);
    virtual std::shared_ptr<State> openField(StructureField field);

    // The note key plays its pitch in the octave of the staff.
    virtual std::shared_ptr<State> note(KeyPlace place) = 0;
    // A fret on the string of the cursor, typed on a tab row.
    virtual std::shared_ptr<State> fret(int fret);
    virtual std::shared_ptr<State> rest() = 0;
    virtual std::shared_ptr<State> tie() = 0;
    // Q starts a note value with no key typed yet.
    virtual std::shared_ptr<State> startNoteValue();
    // `key` is a digit, '.' or '/'.
    virtual std::shared_ptr<State> typeNoteValue(char key) = 0;
    virtual std::shared_ptr<State> confirm() = 0;
    virtual std::shared_ptr<State> cancel() = 0;
    virtual std::shared_ptr<State> backspace() = 0;
    virtual std::shared_ptr<State> deleteForward();
    virtual std::shared_ptr<State> noteUp(KeyPlace place);
    // Finishes the open chord, if any, such as before a save.
    virtual std::shared_ptr<State> finishChord();

    template <typename T>
    std::shared_ptr<T> makeNext()
    {
        auto state = std::make_shared<T>();
        state->editor = editor;
        return state;
    }
};

class NormalState : public State {
public:
    std::shared_ptr<State> startNoteValue() override;
    std::shared_ptr<State> note(KeyPlace place) override;
    // A fret enters a chord of one note, which stays open only in hold. Chords of frets are typed in hold.
    std::shared_ptr<State> fret(int fret) override;
    std::shared_ptr<State> rest() override;
    std::shared_ptr<State> tie() override;
    std::shared_ptr<State> typeNoteValue(char key) override;
    std::shared_ptr<State> confirm() override;
    std::shared_ptr<State> cancel() override;
    std::shared_ptr<State> backspace() override;
};

// Note keys are down, or hold is on, and the chord that they enter is open.
// More note keys add to the chord, and it is finished when all of them are up, unless hold is on.
// A rest or a tie finishes the chord, then follows it. The keys still down then belong to the finished chord.
class ChordState : public State {
public:
    // The notes of the chord whose keys are down, by the places of the keys.
    std::map<KeyPlace, ID> pressedNotes;
    // The note added to the chord last.
    ID lastNote;

    // Takes out the note added last. The chord is finished when the keys still down are up then.
    std::shared_ptr<State> undo() override;
    std::shared_ptr<State> redo() override;
    // Moves the notes whose keys are down.
    // With no key down, as in hold, it moves the note added last.
    std::shared_ptr<State> movePitch(int delta, PitchStep step) override;
    // Changes the notes that movePitch moves.
    std::shared_ptr<State> respell(Spelling spelling) override;
    std::shared_ptr<State> toggleHold() override;
    // The cursor stays at the open chord.
    std::shared_ptr<State> moveCursorByEvent(int direction) override;
    std::shared_ptr<State> moveCursorByMeasure(int direction) override;
    std::shared_ptr<State> moveCursorToMeasure(int measureNumber) override;
    std::shared_ptr<State> moveCursorToRow(int direction) override;
    std::shared_ptr<State> moveCursorToVoice(int direction) override;
    // Finishes the chord first, since the open chord must stay the last command.
    std::shared_ptr<State> cycleNotation() override;
    std::shared_ptr<State> movePart(int direction) override;
    std::shared_ptr<State> openField(StructureField field) override;

    std::shared_ptr<State> note(KeyPlace place) override;
    std::shared_ptr<State> fret(int fret) override;
    std::shared_ptr<State> rest() override;
    std::shared_ptr<State> tie() override;
    // A note value cannot change in the middle of a chord, so the keys are ignored.
    std::shared_ptr<State> typeNoteValue(char key) override;
    // In hold, finishes the chord.
    std::shared_ptr<State> confirm() override;
    // In hold, takes the chord out.
    std::shared_ptr<State> cancel() override;
    std::shared_ptr<State> backspace() override;
    std::shared_ptr<State> deleteForward() override;
    std::shared_ptr<State> noteUp(KeyPlace place) override;
    std::shared_ptr<State> finishChord() override;

private:
    // The notes whose keys are down, or else the note added last.
    std::vector<ID> changedNotes() const;
    std::shared_ptr<State> finishIfReleased();
};

// A note value is being typed. The note value before it stays in effect until it is confirmed.
class NoteValueState : public State {
public:
    std::string keys;
    // Set when confirming failed. The keys stay, so they can be fixed.
    std::optional<std::string> error;

    std::shared_ptr<State> note(KeyPlace place) override;
    std::shared_ptr<State> rest() override;
    std::shared_ptr<State> tie() override;
    std::shared_ptr<State> typeNoteValue(char key) override;
    std::shared_ptr<State> confirm() override;
    std::shared_ptr<State> cancel() override;
    std::shared_ptr<State> backspace() override;

private:
    bool confirmNoteValue();
};

// A field of the status area is open, for one of the values of StructureField.
// Controller passes it the keys as characters, and no other action. See docs/decisions/0060-fields-for-structure.md.
class FieldState : public State {
public:
    StructureField field;
    std::string keys;
    // Set when confirming failed. The keys stay, so they can be fixed.
    std::optional<std::string> error;

    // `key` is a character of the keys in StructureInput.h.
    std::shared_ptr<State> typeKey(char key);

    std::shared_ptr<State> note(KeyPlace place) override;
    std::shared_ptr<State> rest() override;
    std::shared_ptr<State> tie() override;
    std::shared_ptr<State> typeNoteValue(char key) override;
    std::shared_ptr<State> confirm() override;
    std::shared_ptr<State> cancel() override;
    std::shared_ptr<State> backspace() override;

private:
    // Puts the value in the document, or sets `error`.
    bool confirmField();
    std::expected<void, std::string> confirmPart(int direction);
};
