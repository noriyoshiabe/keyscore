#pragma once

#include "Responder.h"
#include "Document.h"
#include "Editor.h"
#include "State.h"
#include "MusicFont.h"
#include "ViewContext.h"
#include "RootView.h"
#include "LayoutResolver.h"

class Controller : public Document::Observer, public Responder {
public:
    class Observer {
    public:
        virtual ~Observer() = default;
        virtual void update(Controller &controller) = 0;
    };

    Controller(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font);

    std::shared_ptr<Document> document;
    std::unique_ptr<Editor> editor;
    std::unique_ptr<State> state;
    std::shared_ptr<const MusicFont> font;
    std::shared_ptr<ViewContext> viewContext;
    std::unique_ptr<RootView> rootView;
    std::unique_ptr<LayoutResolver> layoutResolver;

    void addObserver(std::shared_ptr<Observer> observer);

    void update(Document &document) override;

private:
    void notify();
    std::vector<std::weak_ptr<Observer>> observers;
};
