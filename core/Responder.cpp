#include "Responder.h"

#include <functional>
#include <memory>

std::shared_ptr<Responder> Responder::nextResponder()
{
    return nullptr;
}

std::function<void(Responder &, Action &)> Responder::requestAction(Action &action)
{
    if (auto next = nextResponder()) {
        return next->requestAction(action);
    }

    return nullptr;
}
