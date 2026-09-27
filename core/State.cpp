#include "State.h"

#include "Document.h"

#include <memory>

void NormalState::entry()
{
}

void NormalState::exit()
{
}

std::unique_ptr<State> NormalState::undo()
{
    editor->undo();
    return nullptr;
}

std::unique_ptr<State> NormalState::redo()
{
    editor->redo();
    return nullptr;
}

std::unique_ptr<State> NormalState::select(std::shared_ptr<const ClefEvent> clefEvent)
{
    editor->select(clefEvent->id);
    return nullptr;
}

std::unique_ptr<State> NormalState::select(std::shared_ptr<const TimeSignature> timeSignature)
{
    editor->select(timeSignature->id);
    return nullptr;
}

std::unique_ptr<State> NormalState::select(std::shared_ptr<const Note> note)
{
    editor->select(note->id);
    return nullptr;
}

std::unique_ptr<State> NormalState::deselect()
{
    editor->deselect();
    return nullptr;
}

std::unique_ptr<State> NormalState::note(NoteStep step)
{
    editor->note(step);
    return nullptr;
}
