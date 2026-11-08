#pragma once

#include "Cursor.h"
#include "Document.h"
#include "Type.h"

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

    virtual std::string description() = 0;
};

// Deletes a note event, and moves the later events of the voice forward.
// Ties to it are removed, and slurs that start or end on it are shortened, or removed when nothing is left under them.
class DeleteEventCommand : public Command {
public:
    DeleteEventCommand(Editor &editor, std::shared_ptr<VoiceEvent> event);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    std::string description() override;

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

    std::string description() override;

private:
    std::vector<std::pair<std::shared_ptr<Note>, Pitch>> newPitches;
    std::vector<std::pair<std::shared_ptr<Note>, Pitch>> oldPitches;
};

// Enters a chord at the cursor, and moves the later events of the voice back.
// The chord stays open while its keys are down.
// addNote and moveNotes change it within the same undo step, and finish moves the cursor past it.
class ChordCommand : public Command {
public:
    // A chord without notes, which is a rest.
    explicit ChordCommand(Editor &editor);
    // `alter` is none to take the alter in effect.
    ChordCommand(Editor &editor, NoteStep step, std::optional<int> alter);
    // A chord with the pitches of `tiedFrom`, which is tied to it.
    ChordCommand(Editor &editor, const NoteEvent &tiedFrom);

    void execute(Editor &editor) override;
    void undo(Editor &editor) override;

    // Returns the ID of the new note, or of the note in the chord that has the pitch already.
    ID addNote(Editor &editor, NoteStep step, std::optional<int> alter);
    ID firstNoteID() const;
    void moveNotes(Editor &editor, const std::vector<ID> &noteIDs, int delta);
    void finish(Editor &editor);

    std::string description() override;

private:
    std::shared_ptr<Voice> voice;
    std::shared_ptr<NoteEvent> noteEvent;
    std::unordered_set<ID> selectedIDs;
    Cursor cursor;
    bool finished = false;
    // The notes before that tie to this chord, and whether they were tied before.
    std::vector<std::pair<std::shared_ptr<Note>, bool>> tiesFrom;
    // In slur, the chord before, which this chord is slurred or tied to when it is finished.
    std::shared_ptr<NoteEvent> slurFrom;
    // The slur that this chord extends, with its end before, or a new one when there is no end before.
    std::shared_ptr<Slur> slur;
    std::optional<ID> slurEndBefore;

    void slurToChordBefore(Editor &editor);
    void applySlur(Editor &editor);

    std::shared_ptr<Note> makeNote(Editor &editor, NoteStep step, std::optional<int> alter) const;
};
