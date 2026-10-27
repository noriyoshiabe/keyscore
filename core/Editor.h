#pragma once

#include "Command.h"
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

    Fraction caretTime;
    NoteValue selectedNoteValue;

    void addObserver(std::shared_ptr<Observer> observer);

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
