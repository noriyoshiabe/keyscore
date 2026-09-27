#include "Editor.h"

#include "Command.h"
#include "Document.h"
#include "Type.h"

#include <memory>
#include <stack>

void Editor::addObserver(std::shared_ptr<Observer> observer)
{
    observers.push_back(observer); 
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
    if (!canUndo()) {
        return;
    }

    auto command = undoStack.top();
    undoStack.pop();
    command->undo(*this);
    redoStack.push(command);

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
    auto command = std::make_shared<SelectCommand>(targetID);
    execute(command);
}

void Editor::deselect()
{
    auto command = std::make_shared<DeselectCommand>();
    execute(command);
}

void Editor::note(NoteStep step)
{
    auto command = std::make_shared<NoteCommand>(*this, step);
    execute(command);
}
