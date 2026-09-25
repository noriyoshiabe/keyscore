#pragma once

#include "Action.h"
#include "Document.h"
#include "Editor.h"
#include "LayoutResolver.h"
#include "MusicFont.h"
#include "Responder.h"
#include "State.h"
#include "ViewInflater.h"
#include "Window.h"

#include <functional>
#include <memory>
#include <vector>

class Controller : public Responder, public Document::Observer, public Editor::Observer {
public:
    class Observer {
    public:
        virtual ~Observer() = default;
        virtual void update(Controller &controller) = 0;
    };

    Controller(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font);

    std::shared_ptr<Document> document;
    std::shared_ptr<Editor> editor;
    std::unique_ptr<State> state;
    std::shared_ptr<Window> window;
    std::unique_ptr<LayoutResolver> layoutResolver;
    std::unique_ptr<ViewInflater> viewInflater;

    void addObserver(std::shared_ptr<Observer> observer);

    void update(Document &document) override;
    void update(Editor &editor) override;

    std::function<void(Responder &, const Action &)> requestAction(const Action &action) override;

private:
    std::vector<std::weak_ptr<Observer>> observers;

    void notify();
    void changeState(std::unique_ptr<State> nextState);
    void actionClick(Responder &from, const Action &action);
};
