#pragma once

#include "Type.h"

#include <format>
#include <string>

enum class EventCode {
    MouseDown,
    MouseUp,
};

enum class MouseButtonKind {
    Left,
    Middle,
    Right,
    Unknown,
};

struct MouseButtonEvent {
    MouseButtonKind kind;
    Point point;
};

class View;

struct Event {
    Event(EventCode code, MouseButtonEvent mouseButton)
        : code(code), mouseButton(mouseButton) {}

    EventCode code;

    union {
        MouseButtonEvent mouseButton;
    };

    Point pointInView(View &view) const;

    std::string description() const;
};

template <>
struct std::formatter<EventCode> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const EventCode eventCode, std::format_context &ctx) const {
#define CASE(v) case EventCode::v: return std::format_to(ctx.out(), "{}", #v)
        switch (eventCode) {
            CASE(MouseDown);
            CASE(MouseUp);
        }
#undef CASE
    }
};

template <>
struct std::formatter<MouseButtonKind> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const MouseButtonKind mouseButtonKind, std::format_context &ctx) const {
#define CASE(v) case MouseButtonKind::v: return std::format_to(ctx.out(), "{}", #v)
        switch (mouseButtonKind) {
            CASE(Left);
            CASE(Middle);
            CASE(Right);
            CASE(Unknown);
        }
#undef CASE
    }
};
