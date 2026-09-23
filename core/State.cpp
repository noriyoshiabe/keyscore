#include "State.h"

#include "Command.h"
#include "Util.h"

#include <memory>

void NormalState::entry()
{
}

void NormalState::exit()
{
}

std::unique_ptr<State> NormalState::process(std::shared_ptr<SelectCommand> command)
{
    util::debugln("NormalState::process() command={}", *command);
    editor->execute(command);
    return nullptr;
}

std::unique_ptr<State> NormalState::process(std::shared_ptr<DeselectCommand> command)
{
    util::debugln("NormalState::process() command={}", *command);
    editor->execute(command);
    return nullptr;
}
