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
#include "Util.h"
#include "View.h"
#include "ViewContext.h"
#include "ViewInflater.h"
#include "Window.h"

#include <functional>
#include <memory>
#include <utility>

std::shared_ptr<Controller> Controller::create(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font)
{
    auto controller = std::make_shared<Controller>(Controller(document, font));
    controller->document->addObserver(controller);
    controller->editor->addObserver(controller);
    controller->window->controller = controller;
    return controller;
}

Controller::Controller(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font) :
    document(document)
{
    editor = std::make_shared<Editor>();
    editor->document = this->document;
    state = std::make_shared<NormalState>();
    state->editor = editor;
    window = std::make_shared<Window>();

    layoutCtx = std::make_shared<LayoutContext>(document, font);
    layoutInflater = std::make_unique<LayoutInflater>();
    layoutInflater->ctx = layoutCtx;

    viewCtx = std::make_shared<ViewContext>(document, editor, state);
    viewInflater = std::make_unique<ViewInflater>();
    viewInflater->ctx = viewCtx;

    auto layout = layoutInflater->inflate();
    window->rootView = viewInflater->inflate(*layout);
    window->rootView->setWindow(window);

    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::C), ActionNoteC});
    keyMap.insert({KeyEquivalent(KeyModifier::Super, Key::Z), ActionUndo});
    keyMap.insert({KeyEquivalent(KeyModifier::Super | KeyModifier::Shift, Key::Z), ActionRedo});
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

void Controller::notifyIfNeeded()
{
    if (needsNotify) {
        notify();
        needsNotify = false;
    }
}

void Controller::update(Document &document)
{
    auto layout = layoutInflater->inflate();
    window->rootView = viewInflater->inflate(*layout);
    window->rootView->setWindow(window);
    window->layout();

    needsNotify = true;
}

void Controller::update(Editor &editor)
{
    needsNotify = true;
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

    needsNotify = true;
}

bool Controller::handleEvent(const Event &event)
{
    if (!event.is<KeyEvent>()) {
        return false;
    }

    auto keyEvent = event.as<KeyEvent>();
    auto it = keyMap.find(KeyEquivalent(keyEvent.modifier, keyEvent.key));
    if (it == keyMap.end()) {
        return false;
    }

    std::shared_ptr<State> nextState;

    switch (it->second) {
    case ActionNoteC:
        nextState = state->note(NoteStep::C);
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

    notifyIfNeeded();

    return true;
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

    auto visited = util::visit_for<
        ClefEventView,
        TimeSignatureView,
        NoteView
    >(from, [&](auto &v) {
        nextState = state->select(v.target);
    });

    if (!visited) {
        nextState = state->deselect();
    }

    if (nextState) {
        changeState(nextState);
    }

    notifyIfNeeded();
}
