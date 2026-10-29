#pragma once

#include "Util.h"

#include <functional>
#include <memory>

class Action;
struct Event;

class Responder : public util::typecast, public std::enable_shared_from_this<Responder> {
public:
    virtual std::shared_ptr<Responder> nextResponder();
    virtual std::function<void(Responder &, const Action &)> respondsTo(const Action &action);

    virtual std::shared_ptr<Responder> dispatchEvent(const Event &event);
    virtual bool handleEvent(const Event &event) { return false; }
};
