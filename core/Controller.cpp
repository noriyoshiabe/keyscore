#include "Controller.h"

#include "Action.h"
#include "Document.h"
#include "Editor.h"
#include "LayoutContext.h"
#include "LayoutResolver.h"
#include "MusicFont.h"
#include "Responder.h"
#include "State.h"
#include "View.h"
#include "ViewInflater.h"
#include "Window.h"

#include <functional>
#include <memory>
#include <print>

Controller::Controller(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font) :
    document(document), font(font)
{
    editor = std::make_unique<Editor>();
    editor->document = this->document;
    state = std::make_unique<State>();
    window = std::make_shared<Window>();

    layoutResolver = std::make_unique<LayoutResolver>();
    layoutResolver->ctx = std::make_shared<LayoutContext>(document, font);
    auto layout = layoutResolver->layout();

    viewInflater = std::make_unique<ViewInflater>();
    window->rootView = viewInflater->inflate(*layout);
    window->rootView->setWindow(window);
}

void Controller::addObserver(std::shared_ptr<Controller::Observer> observer)
{
    observers.push_back(observer); 
}

void Controller::notify()
{
    std::erase_if(observers, [&](auto &&weak) {
        if (auto observer = weak.lock()) {
            observer->update(*this);
            return false;
        }
        return true;
    });
}

void Controller::update(Document &document)
{
    notify();
}

std::function<void(Responder &, Action &)> Controller::requestAction(Action &action)
{
    if (action.is<ActionClick>()) {
        return Action::makeHandler(this, &Controller::actionClick);
    }

    return nullptr;
}

void Controller::actionClick(Responder &from, Action &action)
{
    std::print("Controller::actionClick()");

    if (auto view = dynamic_cast<View *>(&from)) {
        std::print(" from={}", view->name());
    }

    std::println(" action={}", action.description());
}
