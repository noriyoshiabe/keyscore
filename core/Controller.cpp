#include "Controller.h"

#include "Document.h"
#include "Editor.h"
#include "LayoutContext.h"
#include "LayoutResolver.h"
#include "MusicFont.h"
#include "State.h"
#include "ViewInflater.h"
#include "Window.h"

#include <memory>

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

void Controller::update(Document &document) {
    notify();
}
