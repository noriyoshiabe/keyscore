#pragma once

#include <functional>
#include <memory>

class Action;
class Event;

class Responder : public std::enable_shared_from_this<Responder> {
public:
    virtual std::shared_ptr<Responder> nextResponder();
    virtual std::function<void(Responder &, const Action &)> requestAction(const Action &action);

    virtual std::shared_ptr<Responder> dispatchEvent(const Event &event);
    virtual bool handleEvent(const Event &event) { return false; }
};
