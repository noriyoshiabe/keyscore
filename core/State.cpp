#include "State.h"

#include "Document.h"
#include "Event.h"
#include "NoteValueInput.h"
#include "Type.h"

#include <memory>
#include <optional>

std::shared_ptr<State> State::undo()
{
    editor->undo();
    return nullptr;
}

std::shared_ptr<State> State::redo()
{
    editor->redo();
    return nullptr;
}

std::shared_ptr<State> State::select(ID id)
{
    editor->select(id);
    return nullptr;
}

std::shared_ptr<State> State::deselect()
{
    editor->deselect();
    return nullptr;
}

std::shared_ptr<State> State::moveOctave(int delta)
{
    editor->moveOctave(delta);
    return nullptr;
}

std::shared_ptr<State> State::movePitch(int delta)
{
    editor->movePitch(delta);
    return nullptr;
}

std::shared_ptr<State> State::keyUp(Key key)
{
    return nullptr;
}

std::shared_ptr<State> NormalState::note(NoteStep step, std::optional<int> alter)
{
    editor->note(step, alter);
    return nullptr;
}

std::shared_ptr<State> NormalState::typeNoteValue(char key)
{
    auto next = makeNext<NoteValueState>();
    next->keys = key;
    return next;
}

std::shared_ptr<State> NormalState::confirm()
{
    return nullptr;
}

std::shared_ptr<State> NormalState::cancel()
{
    return nullptr;
}

std::shared_ptr<State> NormalState::backspace()
{
    return nullptr;
}

std::shared_ptr<State> NoteValueState::note(NoteStep step, std::optional<int> alter)
{
    if (!confirmNoteValue()) {
        return nullptr;
    }
    auto normal = makeNext<NormalState>();
    auto next = normal->note(step, alter);
    return next ? next : normal;
}

std::shared_ptr<State> NoteValueState::typeNoteValue(char key)
{
    keys += key;
    error.reset();
    return nullptr;
}

std::shared_ptr<State> NoteValueState::confirm()
{
    return confirmNoteValue() ? makeNext<NormalState>() : nullptr;
}

std::shared_ptr<State> NoteValueState::cancel()
{
    return makeNext<NormalState>();
}

std::shared_ptr<State> NoteValueState::backspace()
{
    keys.pop_back();
    error.reset();
    return keys.empty() ? makeNext<NormalState>() : nullptr;
}

bool NoteValueState::confirmNoteValue()
{
    auto noteValue = parseNoteValue(keys);
    if (!noteValue) {
        error = noteValue.error();
        return false;
    }
    editor->noteValue(*noteValue);
    return true;
}
