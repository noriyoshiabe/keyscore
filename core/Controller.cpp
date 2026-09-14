#include "Controller.h"
#include "Document.h"

Controller::Controller(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font) :
    document(document), font(font)
{
    editor = std::make_unique<Editor>();
    editor->document = this->document;
    state = std::make_unique<State>();
    viewContext = std::make_shared<ViewContext>();
    viewContext->document = document;
    viewContext->font = font;
    rootView = std::make_shared<RootView>();
    rootView->vc = viewContext;
    layoutResolver = std::make_unique<LayoutResolver>();
    layoutResolver->vc = viewContext;
    layoutResolver->rootView = rootView;

    layoutResolver->layout();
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
