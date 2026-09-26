#include "Controller.h"

#include "Action.h"
#include "Command.h"
#include "Document.h"
#include "Editor.h"
#include "Event.h"
#include "Layout.h"
#include "LayoutContext.h"
#include "LayoutResolver.h"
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

Controller::Controller(std::shared_ptr<Document> document, std::shared_ptr<const MusicFont> font) :
    document(document)
{
    editor = std::make_shared<Editor>();
    editor->document = this->document;
    state = std::make_unique<NormalState>();
    state->editor = editor;
    window = std::make_shared<Window>();

    layoutResolver = std::make_unique<LayoutResolver>();
    layoutResolver->ctx = std::make_shared<LayoutContext>(document, font);
    auto layout = layoutResolver->layout();

    viewInflater = std::make_unique<ViewInflater>();
    viewInflater->ctx = std::make_shared<ViewContext>(editor);
    window->rootView = viewInflater->inflate(*layout);
    window->rootView->setWindow(window);

    keyMap.insert({KeyEquivalent(KeyModifier::None, Key::C), ActionNoteC});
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

void Controller::update(Document &document)
{
    notify();
}

void Controller::update(Editor &editor)
{
    notify();
}

void Controller::changeState(std::unique_ptr<State> nextState)
{
    if (!nextState) {
        return;
    }

    state->exit();
    state = std::move(nextState);
    state->entry();
}

bool Controller::handleEvent(const Event &event)
{
    if (!event.is<KeyEvent>()) {
        return false;
    }

    auto keyEvent = event.as<const KeyEvent>();
    if (auto it = keyMap.find(KeyEquivalent(keyEvent.modifier, keyEvent.key)); it != keyMap.end()) {
        auto action = it->second;
        util::debugln("Controller::handleEvent() action={}", action);
    }
    
    return true;
}

std::function<void(Responder &, const Action &)> Controller::requestAction(const Action &action)
{
    if (action == ActionClick) {
        return Action::makeHandler(this, &Controller::actionClick);
    }

    return nullptr;
}

void Controller::actionClick(Responder &from, const Action &action)
{
    std::unique_ptr<State> nextState;

    if (auto v = from.cast<const ClefEventView>()) {
        nextState = state->select(v->layout->as<const ClefEventLayout>().clefEvent);
    }
    else if (auto v = from.cast<const TimeSignatureView>()) {
        nextState = state->select(v->layout->as<const TimeSignatureLayout>().timeSignature);
    }
    else if (auto v = from.cast<const NoteView>()) {
        nextState =  state->select(v->layout->as<const NoteLayout>().note);
    }
    else {
        nextState =  state->deselect();
    }

    if (nextState) {
        changeState(std::move(nextState));
    }
}
