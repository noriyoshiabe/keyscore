#pragma once

#include "Document.h"
#include "Editor.h"
#include "LayoutResolver.h"
#include "MusicFont.h"
#include "Responder.h"
#include "State.h"
#include "ViewInflater.h"
#include "Window.h"

#include <memory>
#include <vector>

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
    std::shared_ptr<Window> window;
    std::unique_ptr<LayoutResolver> layoutResolver;
    std::unique_ptr<ViewInflater> viewInflater;

    void addObserver(std::shared_ptr<Observer> observer);

    void update(Document &document) override;

private:
    void notify();
    std::vector<std::weak_ptr<Observer>> observers;
};
