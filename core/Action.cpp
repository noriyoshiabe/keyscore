#include "Action.h"

#include "Responder.h"

bool Action::send(Responder &from, const Action &action)
{
    if (auto perform = from.respondsTo(action)) {
        perform(from, action);
        return true;
    }

    return false;
}
