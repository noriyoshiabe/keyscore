#include "Event.h"

#include "View.h"
#include "Type.h"

#include <format>
#include <string>

Point Event::pointInView(View &view) const
{
    Point point = {0, 0};

    switch (code) {
    case EventCode::MouseDown:
    case EventCode::MouseUp:
        point = mouseButton.point;
        break;
    default:
        return point;
    }

    point -= view.frame.origin + view.offset;

    auto v = view.parent.lock();
    while (v) {
        point -= v->frame.origin + v->offset;
        v = v->parent.lock();
    }

    return point;
}

std::string Event::description() const
{
    std::string result = std::format("Event(code={}", code);

    switch (code) {
    case EventCode::MouseDown:
    case EventCode::MouseUp:
        result += std::format(" kind={} point={},{}", mouseButton.kind, mouseButton.point.x, mouseButton.point.y);
        break;
    }

    return result + ")";
}
