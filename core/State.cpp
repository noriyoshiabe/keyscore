#include "State.h"

#include "Document.h"
#include "Event.h"
#include "Type.h"

#include <memory>

void NormalState::entry()
{
}

void NormalState::exit()
{
}

std::shared_ptr<State> NormalState::undo()
{
    editor->undo();
    return nullptr;
}

std::shared_ptr<State> NormalState::redo()
{
    editor->redo();
    return nullptr;
}

std::shared_ptr<State> NormalState::select(ID id)
{
    editor->select(id);
    return nullptr;
}

std::shared_ptr<State> NormalState::deselect()
{
    editor->deselect();
    return nullptr;
}

std::shared_ptr<State> NormalState::note(NoteStep step)
{
    editor->note(step);
    return nullptr;
}

std::shared_ptr<State> NormalState::number(int number)
{
    switch (number) {
    case 1:
        editor->noteValue({.time = {1, 1}, .base = NoteValueBase::whole, .dots = 0});
        break;
    case 2:
        editor->noteValue({.time = {1, 2}, .base = NoteValueBase::half, .dots = 0});
        break;
    case 4:
        editor->noteValue({.time = {1, 4}, .base = NoteValueBase::quarter, .dots = 0});
        break;
    case 8:
        editor->noteValue({.time = {1, 8}, .base = NoteValueBase::eighth, .dots = 0});
        break;
    }
    return nullptr;
}

std::shared_ptr<State> NormalState::keyUp(Key key)
{
    return nullptr;
}
