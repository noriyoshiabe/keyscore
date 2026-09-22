#pragma once

#include "Command.h"
#include "Editor.h"

#include <memory>

class State {
public:
    virtual ~State() = default;

    std::shared_ptr<Editor> editor;

    virtual void entry() = 0;
    virtual void exit() = 0;

    virtual std::unique_ptr<State> process(std::shared_ptr<SelectCommand> command) = 0;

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

    std::unique_ptr<State> process(std::shared_ptr<SelectCommand> command) override;
};

class DummyState : public State {
public:
    void entry() override;
    void exit() override;

    std::unique_ptr<State> process(std::shared_ptr<SelectCommand> command) override;
};
