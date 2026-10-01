#pragma once

#include "Action.h"
#include "Document.h"
#include "Editor.h"
#include "Event.h"
#include "LayoutContext.h"
#include "LayoutResolver.h"
#include "MusicFont.h"
#include "Responder.h"
#include "State.h"
#include "ViewContext.h"
#include "ViewInflater.h"
#include "Window.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

using KeyEquivalent = std::pair<KeyModifier, Key>;

template <>
struct std::hash<KeyEquivalent> {
    std::size_t operator()(const KeyEquivalent &keyEquivalent) const noexcept {
        std::size_t h1 = std::hash<uint16_t>{}(static_cast<uint16_t>(keyEquivalent.first));
        std::size_t h2 = std::hash<uint16_t>{}(static_cast<uint16_t>(keyEquivalent.second));
        return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
    }
};

class Controller : public Responder, public Document::Observer, public Editor::Observer {
public:
    class Observer {
    public:
        virtual ~Observer() = default;
        virtual void update(Controller &controller) = 0;
    };

    static std::shared_ptr<Controller> create(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font);

    std::shared_ptr<Document> document;
    std::shared_ptr<Editor> editor;
    std::shared_ptr<State> state;
    std::shared_ptr<Window> window;
    std::shared_ptr<LayoutContext> layoutCtx;
    std::unique_ptr<LayoutResolver> layoutResolver;
    std::shared_ptr<ViewContext> viewCtx;
    std::unique_ptr<ViewInflater> viewInflater;
    std::unordered_map<KeyEquivalent, const Action> keyMap;

    void addObserver(std::shared_ptr<Observer> observer);

    void update(Document &document) override;
    void update(Editor &editor) override;

    bool handleEvent(const Event &event) override;
    std::function<void(Responder &, const Action &)> respondsTo(const Action &action) override;

private:
    Controller(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font);

    std::vector<std::weak_ptr<Observer>> observers;
    bool needsNotify;

    void notify();
    void notifyIfNeeded();
    void changeState(std::shared_ptr<State> nextState);
    void actionClick(Responder &from, const Action &action);
};
