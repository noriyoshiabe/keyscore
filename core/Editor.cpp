#include "Editor.h"

#include "Command.h"
#include "Document.h"
#include "Type.h"

#include <memory>
#include <stack>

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

void Editor::note(NoteStep step)
{
    auto command = std::make_shared<NoteCommand>(*this, step);
    execute(command);
}

void Editor::noteValue(NoteValue noteValue)
{
    selectedNoteValue = noteValue;
    notify();
}
