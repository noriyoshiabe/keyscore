#include "Observer.h"

void Subject::addObserver(std::shared_ptr<Observer> observer)
{
    observers.push_back(observer); 
}

void Subject::notify()
{
    std::erase_if(observers, [](auto&& weak) {
        if (auto observer = weak.lock()) {
            observer->update();
            return false;
        }
        return true;
    });
}
