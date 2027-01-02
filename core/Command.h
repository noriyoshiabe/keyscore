#pragma once

#include "Cursor.h"
#include "Document.h"
#include "Instrument.h"
#include "Type.h"

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

class Editor;

class Command {
public:
    virtual ~Command() = default;

    virtual void execute(Editor &editor) = 0;
    virtual void undo(Editor &editor) {}
    virtual void redo(Editor &editor) { execute(editor); }

    // One line for the trace of the edits, such as "Chord C4 E4 G4, 1/4, at part 1, staff 1, voice 1, time 3/4".
    virtual std::string description() const = 0;
};

// Deletes a note event, and moves the later events of the voice forward.
// In a tuplet, the event leaves an empty part, and the tuplet goes away with its last event, moving the later events.
// Ties to it are removed, and slurs that start or end on it are shortened, or removed when nothing is left under them.
class DeleteEventCommand : public Command {
public:
    DeleteEventCommand(Editor &editor, std::shared_ptr<VoiceEvent> event);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() const override;

private:
    struct SlurChange {
        std::shared_ptr<Slur> slur;
        // Removed instead of shortened.
        bool removed;
        ID oldStart;
        ID oldEnd;
        ID newStart;
        ID newEnd;
    };

    std::shared_ptr<Voice> voice;
    std::shared_ptr<VoiceEvent> event;
    std::unordered_set<ID> selectedIDs;
    Cursor cursor;
    std::vector<std::shared_ptr<Note>> tiesTo;
    std::vector<SlurChange> slurChanges;
    // The tuplet that goes away with its last event.
    std::shared_ptr<TupletGroup> emptiedTuplet;
    // Where the later events move forward from, and how far.
    Fraction shiftFrom;
    Fraction shift;
};

// Where a chord or a rest of the selected note value goes at the cursor.
// See docs/decisions/0011-tuplet-groups.md for how they fill tuplets.
struct Entry {
    // The real duration, such as 1/12 for an eighth of a triplet.
    Fraction duration;
    // How far the events from the cursor on move back.
    Fraction shift;
    // The tuplet that the first entry of a tuplet value starts.
    std::shared_ptr<TupletGroup> newTuplet;
    // Why the entry does not fit at the cursor, for the status bar, or none when it fits.
    // In a tuplet, an entry fills an empty part with the same ratio, and there may be none.
    std::optional<std::string> refusal;
};

Entry entryAtCursor(const Editor &editor);

// Whether `before`, which ends at the cursor, can be made longer by `entry` instead of a new chord tied to it.
// Both must be outside tuplets, or in the same one. See docs/decisions/0037-tie-chains.md.
bool canExtend(const Voice &voice, const NoteEvent &before, Fraction cursorTime, const Entry &entry);

// Makes the chord before the cursor longer by the selected note value, which a tie does instead of a tied chord.
class ExtendCommand : public Command {
public:
    ExtendCommand(Editor &editor, std::shared_ptr<NoteEvent> before, Entry entry);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() const override;

private:
    std::shared_ptr<Voice> voice;
    std::shared_ptr<NoteEvent> before;
    Entry entry;
    Fraction oldDuration;
    std::unordered_set<ID> selectedIDs;
    Cursor cursor;
};

// Enters a rest at the cursor.
// Rests are not stored: the rest is empty time, which the layout draws as rests.
// See docs/decisions/0036-implicit-rests.md.
// Outside a tuplet the later events of the voice move back, and in a tuplet the part stays empty.
// Past the end of the piece, the piece gets the measures that the rest reaches.
class RestCommand : public Command {
public:
    explicit RestCommand(Editor &editor);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    const std::optional<std::string> &refusal() const { return entry.refusal; }

    std::string description() const override;

private:
    std::shared_ptr<Voice> voice;
    Cursor cursor;
    Entry entry;
    int measuresBefore;
    int measuresAfter;
};

// Takes out the empty time [time, time + duration) of a voice, which the layout draws as rests, and moves the later events forward.
// `emptyTuplet` is a tuplet without events in that time, which goes away with it.
class RemoveTimeCommand : public Command {
public:
    RemoveTimeCommand(Editor &editor, Fraction time, Fraction duration, std::shared_ptr<TupletGroup> emptyTuplet = nullptr);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() const override;

private:
    std::shared_ptr<Voice> voice;
    Cursor cursor;
    Fraction time;
    Fraction duration;
    std::shared_ptr<TupletGroup> emptyTuplet;
};

// Changes the notation of a staff.
// A part without a tuning gets the guitar preset, so that a tab staff has strings to draw.
// TODO: Replace it with commands to choose the notation and the tuning. Until then only a key in debug builds uses it.
class NotationCommand : public Command {
public:
    NotationCommand(std::shared_ptr<Staff> staff, StaffNotation notation);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() const override;

private:
    std::shared_ptr<Staff> staff;
    std::shared_ptr<Part> part;
    StaffNotation notation;
    StaffNotation oldNotation;
    std::vector<Pitch> oldTuning;
    int oldOctaveTransposition;
    // The notes of the part that got tab positions with the new tuning.
    std::vector<std::shared_ptr<Note>> placedNotes;
};

// Adds a part for an instrument at an index, and moves the cursor to its first staff.
class AddPartCommand : public Command {
public:
    AddPartCommand(Editor &editor, const Instrument &instrument, int index);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;
    // The later commands hold the staves and the voices of the part, so the same part comes back.
    void redo(Editor &editor) override;

    std::string description() const override;

private:
    std::shared_ptr<Part> part;
    Instrument instrument;
    int index;
    Cursor cursor;
};

// Removes the part of the cursor. The piece keeps its measures, also those that only this part reached.
class RemovePartCommand : public Command {
public:
    RemovePartCommand(Editor &editor);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() const override;

private:
    std::shared_ptr<Part> part;
    std::unordered_set<ID> selectedIDs;
    Cursor cursor;
    int minimumMeasureCount;
};

// Moves the part of the cursor to another index, with the cursor.
class MovePartCommand : public Command {
public:
    MovePartCommand(Editor &editor, int index);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() const override;

private:
    std::shared_ptr<Part> part;
    int index;
    Cursor cursor;
};

// Changes a part to another instrument. The notes keep their written pitches.
// A note stays on its string if the string plays it in the new tuning, and gets a string again otherwise.
class InstrumentCommand : public Command {
public:
    InstrumentCommand(Editor &editor, std::shared_ptr<Part> part, const Instrument &instrument);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() const override;

private:
    struct OldStaff {
        std::shared_ptr<Staff> staff;
        StaffNotation notation;
        std::shared_ptr<ClefEvent> clef;
    };

    std::shared_ptr<Part> part;
    Instrument instrument;
    std::unordered_set<ID> selectedIDs;
    Cursor cursor;
    // The staves with the instrument, of which those that the part did not have are new.
    std::vector<std::shared_ptr<Staff>> staffs;
    std::vector<std::shared_ptr<ClefEvent>> clefs;

    std::string oldName;
    std::string oldShortName;
    std::vector<Pitch> oldTuning;
    int oldOctaveTransposition;
    std::vector<OldStaff> oldStaffs;
    std::vector<std::pair<std::shared_ptr<Note>, std::optional<TabPosition>>> oldTabs;
};

// Puts a time signature at the start of a measure, in place of the one there, or removes the one there when `timeSignature` is null.
// The time signatures, key signatures and barlines after it keep their measure numbers, and move to the times of those measures.
// The notes and the clefs keep their times. See docs/decisions/0060-fields-for-structure.md.
class TimeSignatureCommand : public Command {
public:
    TimeSignatureCommand(Fraction time, std::shared_ptr<TimeSignature> timeSignature);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() const override;

private:
    Fraction time;
    std::shared_ptr<TimeSignature> timeSignature;
    // Those at `time` and after it before the command.
    std::map<Fraction, std::shared_ptr<TimeSignature>> oldTimeSignatures;
    std::map<Fraction, std::shared_ptr<KeySignature>> oldKeySignatures;
    std::map<Fraction, std::shared_ptr<Barline>> oldBarlines;

    void removeFromTime(Document &document);
};

// Puts a key signature at its time, in place of the one there, or removes the one at `time` when `keySignature` is null.
class KeySignatureCommand : public Command {
public:
    KeySignatureCommand(Editor &editor, Fraction time, std::shared_ptr<KeySignature> keySignature);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() const override;

private:
    Fraction time;
    std::shared_ptr<KeySignature> keySignature;
    std::shared_ptr<KeySignature> oldKeySignature;
};

// Puts a barline at the start of the measure that it ends, as Document stores it, in place of the one there.
// Removes the one at `time` when `barline` is null.
class BarlineCommand : public Command {
public:
    BarlineCommand(Editor &editor, Fraction time, std::shared_ptr<Barline> barline);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() const override;

private:
    Fraction time;
    std::shared_ptr<Barline> barline;
    std::shared_ptr<Barline> oldBarline;
};

// Puts a clef on a staff at its time, in place of the one there, or removes the one at `time` when `clefEvent` is null.
class ClefCommand : public Command {
public:
    ClefCommand(std::shared_ptr<Staff> staff, Fraction time, std::shared_ptr<ClefEvent> clefEvent);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() const override;

private:
    std::shared_ptr<Staff> staff;
    Fraction time;
    std::shared_ptr<ClefEvent> clefEvent;
    std::shared_ptr<ClefEvent> oldClefEvent;
};

// Changes the pitches of notes, keeping the cursor and the selection.
class PitchCommand : public Command {
public:
    PitchCommand(std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    // Whether `newPitches` are for the same notes, in the same order.
    bool changesSameNotes(const std::vector<std::pair<std::shared_ptr<Note>, Pitch>> &newPitches) const;
    // Changes the pitches again, within this undo step.
    void changeAgain(Editor &editor, std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches);

    std::string description() const override;

private:
    std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches;
    std::vector<std::pair<std::shared_ptr<Note>, Pitch>> oldPitches;
    std::vector<std::optional<TabPosition>> oldTabs;
};

// Moves a note to another string with the same pitch, keeping the selection.
// Undo takes the cursor back to the string where it was.
class TabPositionCommand : public Command {
public:
    TabPositionCommand(Editor &editor, std::shared_ptr<Note> note, TabPosition tab);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    bool changesSameNote(const std::shared_ptr<Note> &note) const { return this->note == note; }
    // Moves the note again, within this undo step.
    void changeAgain(Editor &editor, TabPosition tab);

    std::string description() const override;

private:
    std::shared_ptr<Note> note;
    TabPosition tab;
    std::optional<TabPosition> oldTab;
    Cursor cursor;
};

// Enters a chord at the cursor, and moves the later events of the voice back.
// The chord stays open while its keys are down.
// addNote, undoStep, changePitches and moveNoteToString change it within the same undo step, and finish moves the cursor past it.
class ChordCommand : public Command {
public:
    // A chord of the note `semitones` from C0.
    ChordCommand(Editor &editor, int semitones);
    // A chord with the pitches of `tiedFrom`, which is tied to it.
    ChordCommand(Editor &editor, const NoteEvent &tiedFrom);
    // A chord of the note that `tab` plays.
    ChordCommand(Editor &editor, TabPosition tab);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    // Why the chord does not fit at the cursor, or none when it fits.
    const std::optional<std::string> &refusal() const { return entry.refusal; }

    // Returns the ID of the new note, or of the note in the chord that sounds the same already.
    ID addNote(Editor &editor, int semitones);
    // Adds the note that `tab` plays, in place of the note on the same string, since a string plays one note at a time.
    ID addNote(Editor &editor, TabPosition tab);
    // Whether undo in the open chord takes back a step of it, instead of taking the chord out.
    // Taking out its only note takes out the chord. See docs/decisions/0058-undo-steps-in-an-open-chord.md.
    bool canUndoStep() const;
    // Takes back the last step: a note added, with its moves and the note it took the place of, or a move to another string.
    void undoStep(Editor &editor);
    ID firstNoteID() const;
    // The note added last that is still in the chord.
    ID lastNoteID() const;
    // Gives the notes the pitches that `newPitch` returns for them.
    void changePitches(Editor &editor, const std::vector<ID> &noteIDs, const std::function<Pitch(const Note &)> &newPitch);
    // Moves a note of the chord to another string, which it then keeps.
    void moveNoteToString(Editor &editor, std::shared_ptr<Note> note, TabPosition tab);
    std::shared_ptr<NoteEvent> chord() const { return noteEvent; }
    void finish(Editor &editor);

    std::string description() const override;

private:
    std::shared_ptr<Voice> voice;
    std::shared_ptr<NoteEvent> noteEvent;
    std::unordered_set<ID> selectedIDs;
    Cursor cursor;
    bool finished = false;
    Entry entry;
    // The notes before that tie to this chord, and whether they were tied before.
    std::vector<std::pair<std::shared_ptr<Note>, bool>> tiesFrom;
    // In slur, the chord before, which this chord is slurred or tied to when it is finished.
    std::shared_ptr<NoteEvent> slurFrom;
    // The slur that this chord extends, with its end before, or a new one when there is no end before.
    std::shared_ptr<Slur> slur;
    std::optional<ID> slurEndBefore;
    // In slur, the chord before with the same pitches, which this chord makes longer instead of being entered, with its duration before.
    std::shared_ptr<NoteEvent> extended;
    Fraction extendedDurationBefore;
    // The notes that keep their strings while the chord is open: those entered by fret, tied from the chord before, or moved to a string by hand.
    // The strings of the others are chosen again whenever the chord changes. See docs/decisions/0051-string-assignment.md.
    std::unordered_set<ID> fixedNotes;

    // A change to the open chord that undo takes back on its own.
    struct Step {
        std::shared_ptr<Note> note;
        // A note added, or else a note moved to another string.
        bool added;
        // The note on the same string that an added note took the place of, with its index in the chord.
        std::shared_ptr<Note> replaced{};
        std::size_t replacedIndex = 0;
        // Where a moved note was, and whether it kept its string.
        std::optional<TabPosition> oldTab{};
        bool wasFixed = false;
    };
    std::vector<Step> steps;

    void placeOnStrings(Editor &editor);

    void slurToChordBefore(Editor &editor);
    void applySlur(Editor &editor);

    std::shared_ptr<Note> makeNote(Editor &editor, int semitones) const;
    std::shared_ptr<Note> makeNote(Editor &editor, TabPosition tab) const;

    // A chord without notes yet, which the other constructors fill.
    explicit ChordCommand(Editor &editor);
};
