#include "State.h"

#include "Command.h"

#include <memory>
#include <print>

void NormalState::entry()
{
}

void NormalState::exit()
{
}

std::unique_ptr<State> NormalState::process(std::shared_ptr<SelectCommand> command)
{
    std::println("NormalState::process() command={}", *command);
    editor->execute(command);
    return nullptr;
}

std::unique_ptr<State> NormalState::process(std::shared_ptr<DeselectCommand> command)
{
    std::println("NormalState::process() command={}", *command);
    editor->execute(command);
    return nullptr;
}
