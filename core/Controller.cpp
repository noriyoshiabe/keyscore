#include "Controller.h"
#include "Document.h"
#include "ViewInflater.h"

Controller::Controller(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font) :
    document(document), font(font)
{
    editor = std::make_unique<Editor>();
    editor->document = this->document;
    state = std::make_unique<State>();
    rootView = std::make_shared<RootView>();
    rootView->font = font;

    layoutResolver = std::make_unique<LayoutResolver>();
    layoutResolver->ctx = std::make_shared<LayoutContext>(document, font);
    auto layout = layoutResolver->layout();

    viewInflater = std::make_unique<ViewInflater>();

    rootView->children.push_back(viewInflater->inflate(*layout));
    rootView->measure();
    rootView->layout();

    std::println(stderr, "{}", rootView->description());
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
