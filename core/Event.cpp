#include "Event.h"

#include "Type.h"
#include "View.h"

#include <algorithm>
#include <format>
#include <string>

Point MouseEvent::pointInView(View &view) const
{
    auto point = this->point - (view.frame.origin + view.offset);

    auto v = view.parent.lock();
    while (v) {
        point -= v->frame.origin + v->offset;
        v = v->parent.lock();
    }

    return point;
}

// Such as "Mouse Down Left at 120.0, 48.5".
std::string MouseEvent::description() const
{
    return std::format("Mouse {} {} at {:.1f}, {:.1f}", type, button, point.x, point.y);
}

// Such as "Key Down Shift+C", "Key Down Up (repeat)" or "Key Down Unknown at Semicolon".
std::string KeyEvent::description() const
{
    auto modifiers = modifier == KeyModifier::None ? "" : std::format("{}+", modifier);
    std::ranges::replace(modifiers, ',', '+');
    auto at = place ? std::format(" at {}", *place) : "";
    return std::format("Key {} {}{}{}{}", type, modifiers, key, at, repeat ? " (repeat)" : "");
}
