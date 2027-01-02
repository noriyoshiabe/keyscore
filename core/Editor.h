#pragma once

#include "Command.h"
#include "Cursor.h"
#include "Document.h"
#include "Instrument.h"
#include "PitchSpelling.h"
#include "RhythmSpelling.h"
#include "Type.h"

#include <expected>
#include <memory>
#include <optional>
#include <stack>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

class Editor : public std::enable_shared_from_this<Editor> {
public:
    class Observer {
    public:
        virtual ~Observer() = default;
        virtual void update(Editor &editor) = 0;
    };

    Editor();

    std::shared_ptr<Document> document;
    std::unordered_set<ID> selectedIDs;
    // In hold, a chord stays open when its keys are up, until it is finished on purpose.
    bool hold = false;
    // In slur, each new chord is slurred to the chord before it.
    bool slur = false;

    Cursor cursor;
    // The written note value, and the ratio when it is a tuplet value.
    NoteValue selectedNoteValue;
    std::optional<TupletRatio> selectedTuplet;

    // The chord being entered while its keys are down, or nullptr.
    std::shared_ptr<ChordCommand> openChord;
    // Why the last key did nothing, for the status bar until the next key.
    std::optional<std::string> notice;

    void addObserver(std::shared_ptr<Observer> observer);

    // Throw std::out_of_range when the cursor points to nothing, which is a bug.
    std::shared_ptr<Staff> cursorStaff() const;
    std::shared_ptr<Voice> cursorVoice() const;
    // The row of the staff that the cursor is on.
    StaffRow cursorRow() const;
    // The string of the cursor on a tab row, within the strings of the tuning.
    int cursorString() const;

    // The octave of the first C of the note keys on the staff of the cursor.
    // It is not saved with the document. See docs/decisions/0010-octave-per-staff.md.
    int octave() const;
    // The note event right before the cursor in its voice, when it has notes.
    std::shared_ptr<NoteEvent> chordBeforeCursor() const;
    // The chord whose notes moveNoteToString moves: the open chord, or else the chord before the cursor.
    std::shared_ptr<NoteEvent> stringMoveChord() const;

    bool canUndo();
    bool canRedo();
    // Whether the document differs from the last save, found by the place in the undo history.
    // So undo back to the saved place makes it unmodified again.
    bool isModified() const;
    void markSaved();
    // In an open chord, takes back its last step, and the chord with its only note.
    void undo();
    void redo();

    void select(ID targetID);
    void deselect();

    // `semitones` is the pitch from C0, which gets its spelling from usualPitch.
    // Both return the ID of the note, which is the one already in the chord for a pitch it has.
    // None when the chord does not fit at the cursor, in a tuplet, and then `notice` says why. See ChordCommand::refusal.
    std::optional<ID> beginChord(int semitones);
    ID addToChord(int semitones);
    // The note that `fret` plays on the string of the cursor, as beginChord and addToChord enter a pitch.
    std::optional<ID> beginFretChord(int fret);
    ID addFretToChord(int fret);
    // Moves notes of the open chord by `delta` steps, within its undo step.
    void moveChordNotes(const std::vector<ID> &noteIDs, int delta, PitchStep step);
    // Changes the spelling of notes of the open chord, within its undo step.
    void respellChordNotes(const std::vector<ID> &noteIDs, Spelling spelling);
    void finishChord();
    // Takes the open chord out, as if it had never been entered.
    void cancelChord();
    void toggleHold();
    void toggleSlur();
    void rest();
    // Enters a chord with the pitches of the chord before the cursor, tied to it.
    void tie();
    // A chord of one note, begun and finished at once.
    void note(int semitones);
    void noteValue(NoteValue noteValue, std::optional<TupletRatio> tuplet = std::nullopt);
    // `direction` is 1 to the right and -1 to the left.
    // An event moves the cursor to the next start or end of an event in the voice, or to a barline in a gap.
    void moveCursorByEvent(int direction);
    // A measure moves the cursor to the start of the next measure, or of this one when the cursor is inside it.
    void moveCursorByMeasure(int direction);
    // Moves the cursor to the start of the measure, or to the end of the piece when the measure is after it.
    void moveCursorToMeasure(int measureNumber);
    // `direction` is 1 down and -1 up, through the rows of the staves of all parts in score order.
    // The cursor keeps its voice and time.
    void moveCursorToRow(int direction);
    // `direction` is 1 for the next voice and -1 for the one before, around the voices of the staff.
    void moveCursorToVoice(int direction);
    // `direction` is 1 to the string below and -1 to the one above, within the strings of the tuning.
    void moveCursorToString(int direction);
    // Deletes the chord that ends at the cursor, or before it the one that starts there.
    // The cursor goes to where it started.
    // In a gap of the voice, they take out the rest that the layout draws there, and move the later events forward.
    void deleteBefore();
    void deleteAfter();
    // Moves the octave that the next notes are entered in. Notes already entered stay.
    // See docs/decisions/0028-octave-keys.md.
    void moveOctave(int delta);
    // Moves the selected notes, or the chord before the cursor, by `delta` steps.
    void movePitch(int delta, PitchStep step);
    // Changes the spelling of the notes that movePitch moves, and of the notes tied to them. It adds no undo step when every note keeps its spelling.
    void respell(Spelling spelling);
    // Moves the note on the string of the cursor, in the open chord or else in the chord before the cursor, to the next string that plays its pitch.
    // `direction` is 1 to the strings below and -1 to those above. Strings that other notes of the chord use are skipped.
    // The cursor goes with the note. When no string is left, nothing changes, and `notice` says why.
    void moveNoteToString(int direction);
    // These put a value at the place for the cursor that docs/input.md gives, in place of the one there.
    // A value already in effect before the place removes the one there instead.
    // They change nothing, and add no undo step, when the value is already in effect at the place.
    void setTimeSignature(int count, int unit);
    void setKeySignature(int fifths);
    void setClef(ClefSign sign, int staffPosition);
    void setBarline(BarlineType barline);
    // Adds a part next to the part of the cursor, and moves the cursor to it. `direction` is 1 below and -1 above.
    void addPart(const Instrument &instrument, int direction);
    // Removes the part of the cursor. The last part of the piece cannot be removed.
    std::expected<void, std::string> removePart();
    // Moves the part of the cursor past the next one, 1 down or -1 up. The cursor goes with it.
    void movePart(int direction);
    // Changes the part of the cursor to another instrument, with its name, tuning, staves and the clefs at the start.
    // The notes keep their written pitches. Staves that the instrument does not have must be empty.
    std::expected<void, std::string> setInstrument(const Instrument &instrument);
    // Changes what the staff of the cursor draws. A tab staff needs a part with a tuning.
    std::expected<void, std::string> setNotation(StaffNotation notation);

private:
    std::vector<std::weak_ptr<Observer>> observers;
    std::unordered_map<ID, int> octaves;

    std::stack<std::shared_ptr<Command>> undoStack;
    std::stack<std::shared_ptr<Command>> redoStack;
    // The top of the undo stack at the last save, or nullptr for an empty stack.
    // It holds the command, so that a new command cannot take its address.
    std::shared_ptr<Command> savedCommand;

    void notify();
    // The last command when it moved pitches, so that the next move of the same notes joins its undo step.
    std::shared_ptr<PitchCommand> lastPitchMove;
    // The last command when it changed spellings, which the next change of the same notes joins.
    // It is apart from lastPitchMove, so that undo takes back a spelling without the move before it.
    std::shared_ptr<PitchCommand> lastRespelling;
    // The last command when it moved a note to another string, so that the next move of the same note joins its undo step.
    std::shared_ptr<TabPositionCommand> lastStringMove;
    void endJoining();

    void execute(std::shared_ptr<Command> command);
    // Joins `last` when it changed the same notes, and makes the command `last` otherwise.
    void changePitches(std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches, std::shared_ptr<PitchCommand> &last);
    std::vector<std::shared_ptr<Note>> pitchTargets() const;
    // The end of the piece, where the cursor can go to enter a note after everything.
    Fraction endTime() const;
    // The rests that the layout draws in the gaps of the cursor voice, in order of time.
    std::vector<SpelledPiece> drawnRests() const;
    // Takes out a drawn rest, moving the later events forward.
    // In a tuplet it only moves the cursor, unless the tuplet has no events, which goes away.
    // With no events after it, there is nothing to move.
    void removeRest(const SpelledPiece &rest);
};
