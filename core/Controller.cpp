#include "Controller.h"

#include "Action.h"
#include "Command.h"
#include "Document.h"
#include "Editor.h"
#include "Event.h"
#include "LayoutContext.h"
#include "LayoutInflater.h"
#include "MusicFont.h"
#include "Responder.h"
#include "State.h"
#include "Type.h"
#include "View.h"
#include "ViewContext.h"
#include "ViewInflater.h"
#include "Window.h"

#include <functional>
#include <memory>
#include <stdexcept>
#include <utility>

std::shared_ptr<Controller> Controller::create(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font)
{
    auto controller = std::make_shared<Controller>(Controller(document, font));
    controller->window->controller = controller;
    return controller;
}

Controller::Controller(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font)
    : document(document)
{
    editor = std::make_shared<Editor>();
    editor->document = document;
    state = std::make_shared<NormalState>();
    state->editor = editor;

    layoutCtx = std::make_shared<LayoutContext>(document, font);
    viewCtx = std::make_shared<ViewContext>(document, editor, state);

    window = std::make_shared<Window>();
    window->layoutInflater = std::make_unique<LayoutInflater>();
    window->layoutInflater->ctx = layoutCtx;
    window->viewInflater = std::make_unique<ViewInflater>();
    window->viewInflater->ctx = viewCtx;

    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::C), ActionNoteC});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::D), ActionNoteD});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::E), ActionNoteE});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::F), ActionNoteF});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::G), ActionNoteG});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::A), ActionNoteA});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::B), ActionNoteB});

    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Num1), ActionNum1});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Num2), ActionNum2});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Num4), ActionNum4});
    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::Num8), ActionNum8});

    keyMap.insert({KeyEquivalent(KeyModifier::Control, Key::Z), ActionUndo});
    keyMap.insert({KeyEquivalent(KeyModifier::Control | KeyModifier::Shift, Key::Z), ActionRedo});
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

void Controller::changeState(std::shared_ptr<State> nextState)
{
    if (!nextState) {
        return;
    }

    state->exit();
    state = nextState;
    state->entry();

    viewCtx->state = state;

    notify();
}

namespace {

// Inserting the same note again and again while a key is held is never meant.
bool ignoresRepeat(const Action &action)
{
    switch (action) {
    case ActionNoteC:
    case ActionNoteD:
    case ActionNoteE:
    case ActionNoteF:
    case ActionNoteG:
    case ActionNoteA:
    case ActionNoteB:
        return true;
    default:
        return false;
    }
}

}

bool Controller::isKeyDown(Key key) const
{
    return heldKeys.contains(key);
}

void Controller::releaseAllKeys()
{
    auto keys = std::exchange(heldKeys, {});
    for (auto key : keys) {
        changeState(state->keyUp(key));
    }
}

bool Controller::handleEvent(const Event &event)
{
    if (!event.is<KeyEvent>()) {
        return false;
    }

    auto &keyEvent = event.as<KeyEvent>();
    switch (keyEvent.type) {
    case KeyEventType::Down:
        keyDown(keyEvent);
        return true;
    case KeyEventType::Up:
        // X11 reports key repeat as pairs of release and press, both marked as repeat.
        if (!keyEvent.repeat) {
            keyUp(keyEvent.key);
        }
        return true;
    }
    throw std::logic_error("Unknown KeyEventType");
}

void Controller::keyDown(const KeyEvent &keyEvent)
{
    if (keyEvent.key != Key::Unknown && !keyEvent.repeat) {
        heldKeys.insert(keyEvent.key);
    }

    auto it = keyMap.find(KeyEquivalent(keyEvent.modifier, keyEvent.key));
    if (it == keyMap.end()) {
        return;
    }
    if (keyEvent.repeat && ignoresRepeat(it->second)) {
        return;
    }

    std::shared_ptr<State> nextState;

    switch (it->second) {
    case ActionNoteC:
        nextState = state->note(NoteStep::C);
        break;
    case ActionNoteD:
        nextState = state->note(NoteStep::D);
        break;
    case ActionNoteE:
        nextState = state->note(NoteStep::E);
        break;
    case ActionNoteF:
        nextState = state->note(NoteStep::F);
        break;
    case ActionNoteG:
        nextState = state->note(NoteStep::G);
        break;
    case ActionNoteA:
        nextState = state->note(NoteStep::A);
        break;
    case ActionNoteB:
        nextState = state->note(NoteStep::B);
        break;
    case ActionNum1:
        nextState = state->number(1);
        break;
    case ActionNum2:
        nextState = state->number(2);
        break;
    case ActionNum4:
        nextState = state->number(4);
        break;
    case ActionNum8:
        nextState = state->number(8);
        break;
    case ActionUndo:
        nextState = state->undo();
        break;
    case ActionRedo:
        nextState = state->redo();
        break;
    }

    if (nextState) {
        changeState(nextState);
    }
}

void Controller::keyUp(Key key)
{
    // A key that went down before the focus came here has no key-up to handle.
    if (heldKeys.erase(key) == 0) {
        return;
    }
    changeState(state->keyUp(key));
}

std::function<void(Responder &, const Action &)> Controller::respondsTo(const Action &action)
{
    if (action == ActionClick) {
        return Action::respondWith(this, &Controller::actionClick);
    }

    return nullptr;
}

void Controller::actionClick(Responder &from, const Action &action)
{
    std::shared_ptr<State> nextState;

    // Elements that the layout makes up, such as the barline at the end of a measure with none in the document, have no ID.
    auto id = from.is<ElementView>() ? from.as<ElementView>().modelID() : ID::zero();
    if (id) {
        nextState = state->select(id);
    }
    else {
        nextState = state->deselect();
    }

    if (nextState) {
        changeState(nextState);
    }
}
