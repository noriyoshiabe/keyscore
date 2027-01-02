#pragma once

#include "Action.h"
#include "Document.h"
#include "Editor.h"
#include "Event.h"
#include "LayoutContext.h"
#include "MusicFont.h"
#include "Responder.h"
#include "State.h"
#include "TextFont.h"
#include "ViewContext.h"
#include "Window.h"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

using KeyEquivalent = std::pair<KeyModifier, Key>;

template <>
struct std::hash<KeyEquivalent> {
    std::size_t operator()(const KeyEquivalent &keyEquivalent) const noexcept
    {
        std::size_t h1 = std::hash<uint16_t>{}(static_cast<uint16_t>(keyEquivalent.first));
        std::size_t h2 = std::hash<uint16_t>{}(static_cast<uint16_t>(keyEquivalent.second));
        return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
    }
};

class Controller : public Responder {
public:
    class Observer {
    public:
        virtual ~Observer() = default;
        virtual void update(Controller &controller) = 0;
    };

    static std::shared_ptr<Controller> create(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font, std::shared_ptr<const TextFont> textFont);

    std::shared_ptr<Document> document;
    std::shared_ptr<Editor> editor;
    std::shared_ptr<State> state;
    std::shared_ptr<Window> window;
    std::shared_ptr<LayoutContext> layoutCtx;
    std::shared_ptr<ViewContext> viewCtx;
    std::unordered_map<KeyEquivalent, const Action> keyMap;
    // The last responder, in the app, for actions such as saving that need its windows and dialogs.
    std::weak_ptr<Responder> appResponder;

    void addObserver(std::shared_ptr<Observer> observer);

    // Treats every held key as released, for when the key-up events will not arrive, such as on focus loss.
    void releaseAllKeys();

    // The input state for the status bar: the note value, the keys of a note value being typed, the octave, the voice, hold and slur.
    std::string statusText();

    // Finishes the open chord, and saves the document as MNX.
    std::expected<void, std::string> save(const std::filesystem::path &filepath);

    bool handleEvent(const Event &event) override;
    std::function<void(Responder &, const Action &)> respondsTo(const Action &action) override;
    std::shared_ptr<Responder> nextResponder() override;

private:
    Controller(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font, std::shared_ptr<const TextFont> textFont);

    std::vector<std::weak_ptr<Observer>> observers;
    // The note keys that are down.
    std::unordered_set<KeyPlace> pressedPlaces;
    // The first digit of a fret on a tab row, 1 or 2, which waits for a second digit. See docs/tab.md.
    std::optional<int> waitingFret;

    void notify();
    void changeState(std::shared_ptr<State> nextState);
    void actionClick(Responder &from, const Action &action);
    // None for a key that does nothing.
    std::optional<Action> actionFor(const KeyEvent &keyEvent) const;
    void keyDown(const KeyEvent &event);
    void keyUp(const KeyEvent &event);
    // `direction` is 1 down and -1 up.
    std::shared_ptr<State> moveCursorByScreen(int direction);
    // A digit, '.' or '/': a fret on a tab row, or else a key of a note value.
    std::shared_ptr<State> typeDigit(char key);
    std::shared_ptr<State> typeFret(char key);
    void typeInField(FieldState &field, const KeyEvent &keyEvent);
    // Finishes the waiting fret with the key that follows it.
    // Returns whether the key is used up, or else it is then handled as usual.
    bool finishWaitingFret(const Action &action, Key key);
};
