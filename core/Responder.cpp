#include "Responder.h"

#include <functional>
#include <memory>

std::shared_ptr<Responder> Responder::nextResponder()
{
    return nullptr;
}

std::function<void(Responder &, const Action &)> Responder::respondsTo(const Action &action)
{
    if (auto next = nextResponder()) {
        return next->respondsTo(action);
    }

    return nullptr;
}

std::shared_ptr<Responder> Responder::dispatchEvent(const Event &event)
{
    if (handleEvent(event)) {
        return shared_from_this();
    }

    if (auto next = nextResponder()) {
        return next->dispatchEvent(event);
    }

    return nullptr;
}
