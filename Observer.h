#pragma once

#include <vector>
#include <memory>

class Observer {
public:
    virtual ~Observer() = default;
    virtual void update() = 0;
};

class Subject {
public:
    void addObserver(std::shared_ptr<Observer> observer);

private:
    std::vector<std::weak_ptr<Observer>> observers;
    void notify();
};
