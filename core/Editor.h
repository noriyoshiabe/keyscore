#pragma once

#include "Document.h"
#include "Type.h"
#include "Command.h"

#include <memory>
#include <unordered_set>
#include <vector>

class Editor {
public:
    class Observer {
    public:
        virtual ~Observer() = default;
        virtual void update(Editor &editor) = 0;
    };

    std::shared_ptr<Document> document;
    std::unordered_set<ID> selectedIDs;

    void addObserver(std::shared_ptr<Observer> observer);
    void notify();

    void execute(std::shared_ptr<Command> command);

private:
    std::vector<std::weak_ptr<Observer>> observers;
};
