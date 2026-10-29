#pragma once

#include "Type.h"
#include "Util.h"

#include <cstdint>
#include <format>
#include <stdexcept>
#include <string>
#include <vector>

enum class MouseEventType {
    Down,
    Up,
    Unknown,
};

enum class MouseButton {
    None,
    Left,
    Middle,
    Right,
};

class View;

struct Event : public util::typecast {
    virtual ~Event() = default;
    virtual std::string description() const = 0;
};

struct MouseEvent : public Event {
    MouseEvent(MouseEventType type, MouseButton button, Point point)
        : type(type), button(button), point(point) {}

    MouseEventType type;
    MouseButton button;
    Point point;

    Point pointInView(View &view) const;

    std::string description() const override;
};

enum class Key : uint16_t {
    Num1,
    Num2,
    Num4,
    Num8,
    A,
    B,
    C,
    D,
    E,
    F,
    G,
    Z,
    Unknown,
};

enum class KeyModifier : uint16_t {
    None = 0,
    Shift = 1 << 0,
    Control = 1 << 1,
    Alt = 1 << 2,
    Super = 1 << 3,
};

constexpr KeyModifier operator|(KeyModifier l, KeyModifier r)
{
    return static_cast<KeyModifier>(
        static_cast<uint16_t>(l) | static_cast<uint16_t>(r));
}

constexpr KeyModifier &operator|=(KeyModifier &l, const KeyModifier &r)
{
    l = l | r;
    return l;
}

constexpr bool operator&(KeyModifier l, KeyModifier r)
{
    return (static_cast<uint16_t>(l) & static_cast<uint16_t>(r)) != 0;
}

struct KeyEvent : public Event {
    KeyEvent(Key key, KeyModifier modifier, bool repeat)
        : key(key), modifier(modifier), repeat(repeat) {}

    Key key;
    KeyModifier modifier;
    bool repeat;

    std::string description() const override;
};

template <>
struct std::formatter<MouseEventType> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const MouseEventType type, std::format_context &ctx) const
    {
#define CASE(v) case MouseEventType::v: return std::format_to(ctx.out(), "{}", #v)
        switch (type) {
            CASE(Down);
            CASE(Up);
            CASE(Unknown);
        }
#undef CASE
        throw std::logic_error("Unknown MouseEventType");
    }
};

template <>
struct std::formatter<MouseButton> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const MouseButton button, std::format_context &ctx) const
    {
#define CASE(v) case MouseButton::v: return std::format_to(ctx.out(), "{}", #v)
        switch (button) {
            CASE(None);
            CASE(Left);
            CASE(Middle);
            CASE(Right);
        }
#undef CASE
        throw std::logic_error("Unknown MouseButton");
    }
};

template <>
struct std::formatter<Key> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const Key key, std::format_context &ctx) const
    {
#define CASE(v) case Key::v: return std::format_to(ctx.out(), "{}", #v)
        switch (key) {
            CASE(Num1);
            CASE(Num2);
            CASE(Num4);
            CASE(Num8);
            CASE(A);
            CASE(B);
            CASE(C);
            CASE(D);
            CASE(E);
            CASE(F);
            CASE(G);
            CASE(Z);
            CASE(Unknown);
        }
#undef CASE
        throw std::logic_error("Unknown Key");
    }
};

template <>
struct std::formatter<KeyModifier> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const KeyModifier modifier, std::format_context &ctx) const
    {
        std::vector<std::string> keys;
        if (modifier & KeyModifier::Shift)
            keys.push_back("Shift");
        if (modifier & KeyModifier::Control)
            keys.push_back("Control");
        if (modifier & KeyModifier::Alt)
            keys.push_back("Alt");
        if (modifier & KeyModifier::Super)
            keys.push_back("Super");
        return std::format_to(ctx.out(), "{}", keys.empty() ? "None" : util::join(keys, ","));
    }
};
