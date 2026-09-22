#include "Editor.h"

#include "Command.h"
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
}
