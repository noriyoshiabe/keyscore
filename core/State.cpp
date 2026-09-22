#include "State.h"

#include "Command.h"

#include <memory>
#include <print>

void NormalState::entry()
{
    std::println("NormalState::entry()");
}

void NormalState::exit()
{
    std::println("NormalState::exit()");
}

std::unique_ptr<State> NormalState::process(std::shared_ptr<SelectCommand> command)
{
    std::println("NormalState::process() command={}", *command);
    editor->execute(command);
    return makeNext<DummyState>();
}

void DummyState::entry()
{
    std::println("DummyState::entry()");
}

void DummyState::exit()
{
    std::println("DummyState::exit()");
}

std::unique_ptr<State> DummyState::process(std::shared_ptr<SelectCommand> command)
{
    std::println("DummyState::process() command={}", *command);
    editor->execute(command);
    return makeNext<NormalState>();
}
