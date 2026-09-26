#include "Editor.h"

#include "Command.h"
#include "Type.h"

#include <memory>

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
    command->execute();
    notify();
}

void Editor::select(ID targetID)
{
    auto command = std::make_shared<SelectCommand>();
    command->editor = shared_from_this();
    command->targetID = targetID;
    execute(command);
}

void Editor::deselect()
{
    auto command = std::make_shared<DeselectCommand>();
    command->editor = shared_from_this();
    execute(command);
}
