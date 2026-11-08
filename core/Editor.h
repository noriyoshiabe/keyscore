#pragma once

#include "Command.h"
#include "Cursor.h"
#include "Document.h"
#include "Type.h"

#include <memory>
#include <optional>
#include <stack>
#include <unordered_map>
#include <unordered_set>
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

    Cursor cursor;
    NoteValue selectedNoteValue;

    // The chord being entered while its keys are down, or nullptr.
    std::shared_ptr<ChordCommand> openChord;
    // The chord entered last, and the cursor right after it. See justEnteredChord.
    struct EnteredChord {
        std::shared_ptr<NoteEvent> noteEvent;
        Cursor cursor;
    };
    std::optional<EnteredChord> enteredChord;

    void addObserver(std::shared_ptr<Observer> observer);

    // Throw std::out_of_range when the cursor points to nothing, which is a bug.
    std::shared_ptr<Staff> cursorStaff() const;
    std::shared_ptr<Voice> cursorVoice() const;

    // The octave that note names enter on the staff of the cursor, from C to B.
    // It is not saved with the document. See docs/decisions/0010-octave-per-staff.md.
    int octave() const;
    // The chord entered last, while the cursor is still right after it. nullptr after the cursor moves for another reason.
    std::shared_ptr<NoteEvent> justEnteredChord() const;

    bool canUndo();
    bool canRedo();
    void undo();
    void redo();

    void select(ID targetID);
    void deselect();

    // `alter` is none to take the alter in effect.
    void beginChord(NoteStep step, std::optional<int> alter = std::nullopt);
    void addToChord(NoteStep step, std::optional<int> alter = std::nullopt);
    void finishChord();
    // A chord of one note, begun and finished at once.
    void note(NoteStep step, std::optional<int> alter = std::nullopt);
    void noteValue(NoteValue noteValue);
    // Moves the octave of the staff, and the open chord or the chord just entered with it.
    void moveOctave(int delta);
    // Moves the selected notes, or the chord before the cursor, by `delta` semitones.
    void movePitch(int delta);

private:
    std::vector<std::weak_ptr<Observer>> observers;
    std::unordered_map<ID, int> octaves;

    std::stack<std::shared_ptr<Command>> undoStack;
    std::stack<std::shared_ptr<Command>> redoStack;

    void notify();
    void execute(std::shared_ptr<Command> command);
    std::vector<std::shared_ptr<Note>> pitchTargets() const;
};
