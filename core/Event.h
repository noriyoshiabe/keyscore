#pragma once

#include "Type.h"

#include <format>
#include <string>

enum class MouseButtonKind {
    Left,
    Middle,
    Right,
    Unknown,
};

class View;

struct Event {
    virtual ~Event() = default;
    virtual std::string description() const = 0;
};

struct MouseEvent : public Event {
    virtual ~MouseEvent() = default;
    MouseEvent(MouseButtonKind kind, Point point) : kind(kind), point(point) {}

    MouseButtonKind kind;
    Point point;

    Point pointInView(View &view) const;
};

struct MouseDownEvent : public MouseEvent {
    MouseDownEvent(MouseButtonKind kind, Point point) : MouseEvent(kind, point) {}
    std::string description() const override;
};
struct MouseUpEvent : public MouseEvent {
    MouseUpEvent(MouseButtonKind kind, Point point) : MouseEvent(kind, point) {}
    std::string description() const override;
};

template <>
struct std::formatter<MouseButtonKind> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const MouseButtonKind kind, std::format_context &ctx) const {
#define CASE(v) case MouseButtonKind::v: return std::format_to(ctx.out(), "{}", #v)
        switch (kind) {
            CASE(Left);
            CASE(Middle);
            CASE(Right);
            CASE(Unknown);
        }
#undef CASE
    }
};
