#include "Action.h"

#include "Responder.h"

bool Action::send(Responder &from, const Action &action)
{
    if (auto handler = from.requestAction(action)) {
        handler(from, action);
        return true;
    }

    return false;
}
