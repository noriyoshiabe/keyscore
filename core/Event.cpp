#include "Event.h"

#include "View.h"
#include "Type.h"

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

std::string MouseEvent::description() const
{
    return std::format("MouseEvent(type={} button={} point={},{})", type, button, point.x, point.y);
}

std::string KeyEvent::description() const
{
    return std::format("KeyEvent(key={} modifier={} repeat={})", key, modifier, repeat);
}
