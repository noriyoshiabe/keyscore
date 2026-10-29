#pragma once

#include "Command.h"
#include "Cursor.h"
#include "Document.h"
#include "Type.h"

#include <memory>
#include <stack>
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

    void addObserver(std::shared_ptr<Observer> observer);

    // Throw std::out_of_range when the cursor points to nothing, which is a bug.
    std::shared_ptr<Staff> cursorStaff() const;
    std::shared_ptr<Voice> cursorVoice() const;

    bool canUndo();
    bool canRedo();
    void undo();
    void redo();

    void select(ID targetID);
    void deselect();

    void note(NoteStep step);
    void noteValue(NoteValue noteValue);

private:
    std::vector<std::weak_ptr<Observer>> observers;

    std::stack<std::shared_ptr<Command>> undoStack;
    std::stack<std::shared_ptr<Command>> redoStack;

    void notify();
    void execute(std::shared_ptr<Command> command);
};
