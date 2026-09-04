#include "Model.h"

void Model::addObserver(std::shared_ptr<ModelObserver> observer)
{
    observers.push_back(observer); 
}

void Model::notify()
{
    std::erase_if(observers, [](auto&& weak) {
        if (auto observer = weak.lock()) {
            observer->update();
            return false;
        }
        return true;
    });
}
