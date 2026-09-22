#include "Action.h"

#include "Responder.h"

#include <format>
#include <string>

bool Action::send(Responder &from, Action &action)
{
    if (auto handler = from.requestAction(action)) {
        handler(from, action);
        return true;
    }

    return false;
}

std::string ActionClick::description() const
{
    return std::format("ActionClick(button={} point={},{})", button, point.x, point.y);
}
