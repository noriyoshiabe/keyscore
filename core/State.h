#pragma once

#include "Document.h"
#include "Editor.h"

#include <memory>

class State {
public:
    virtual ~State() = default;

    std::shared_ptr<Editor> editor;

    virtual void entry() = 0;
    virtual void exit() = 0;

    virtual std::unique_ptr<State> undo() = 0;
    virtual std::unique_ptr<State> redo() = 0;

    virtual std::unique_ptr<State> select(std::shared_ptr<const ClefEvent> clefEvent) = 0;
    virtual std::unique_ptr<State> select(std::shared_ptr<const TimeSignature> timeSignature) = 0;
    virtual std::unique_ptr<State> select(std::shared_ptr<const Note> note) = 0;
    virtual std::unique_ptr<State> deselect() = 0;

    virtual std::unique_ptr<State> note(NoteStep step) = 0;

    template<typename T>
    std::unique_ptr<State> makeNext() {
        auto state = std::make_unique<T>();
        state->editor = editor;
        return state;
    }
};

class NormalState : public State {
public:
    void entry() override;
    void exit() override;

    std::unique_ptr<State> undo() override;
    std::unique_ptr<State> redo() override;

    std::unique_ptr<State> select(std::shared_ptr<const ClefEvent> clefEvent) override;
    std::unique_ptr<State> select(std::shared_ptr<const TimeSignature> timeSignature) override;
    std::unique_ptr<State> select(std::shared_ptr<const Note> note) override;
    std::unique_ptr<State> deselect() override;

    std::unique_ptr<State> note(NoteStep step) override;
};
