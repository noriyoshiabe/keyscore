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

std::string MouseDownEvent::description() const
{
    return std::format("MouseDownEvent(kind={} point={},{}", kind, point.x, point.y);
}

std::string MouseUpEvent::description() const
{
    return std::format("MouseUpEvent(kind={} point={},{}", kind, point.x, point.y);
}
