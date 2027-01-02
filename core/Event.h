#pragma once

#include "Type.h"
#include "Util.h"

#include <cstdint>
#include <format>
#include <optional>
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

enum class KeyEventType {
    Down,
    Up,
};

enum class Key : uint16_t {
    Num0,
    Num1,
    Num2,
    Num3,
    Num4,
    Num5,
    Num6,
    Num7,
    Num8,
    Num9,
    A,
    B,
    C,
    D,
    E,
    F,
    G,
    H,
    I,
    K,
    M,
    N,
    O,
    P,
    Q,
    R,
    S,
    T,
    V,
    W,
    Z,
    Period,
    Slash,
    Minus,
    Equal,
    AsciiCircum,
    Less,
    Greater,
    Space,
    Tab,
    Enter,
    Escape,
    Backspace,
    Delete,
    Left,
    Right,
    Up,
    Down,
    Home,
    End,
    PageUp,
    PageDown,
    Unknown,
};

// The place of a note key on the keyboard, named after the key there on a US keyboard.
// They are in the order of the pitches, a semitone apart, from C. See docs/decisions/0068-piano-keys-by-place.md.
enum class KeyPlace {
    A,
    W,
    S,
    E,
    D,
    F,
    T,
    G,
    Y,
    H,
    U,
    J,
    K,
    O,
    L,
    P,
    Semicolon,
    Quote,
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
    KeyEvent(KeyEventType type, Key key, KeyModifier modifier, bool repeat, std::optional<KeyPlace> place = std::nullopt)
        : type(type), key(key), modifier(modifier), repeat(repeat), place(place) {}

    KeyEventType type;
    Key key;
    KeyModifier modifier;
    bool repeat;
    // None for a key that is not at the place of a note key.
    std::optional<KeyPlace> place;

    std::string description() const override;
};

template <>
struct std::formatter<MouseEventType> : util::plain_formatter {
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
struct std::formatter<MouseButton> : util::plain_formatter {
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
struct std::formatter<KeyEventType> : util::plain_formatter {
    auto format(const KeyEventType type, std::format_context &ctx) const
    {
#define CASE(v) case KeyEventType::v: return std::format_to(ctx.out(), "{}", #v)
        switch (type) {
            CASE(Down);
            CASE(Up);
        }
#undef CASE
        throw std::logic_error("Unknown KeyEventType");
    }
};

template <>
struct std::formatter<Key> : util::plain_formatter {
    auto format(const Key key, std::format_context &ctx) const
    {
#define CASE(v) case Key::v: return std::format_to(ctx.out(), "{}", #v)
        switch (key) {
            CASE(Num0);
            CASE(Num1);
            CASE(Num2);
            CASE(Num3);
            CASE(Num4);
            CASE(Num5);
            CASE(Num6);
            CASE(Num7);
            CASE(Num8);
            CASE(Num9);
            CASE(A);
            CASE(B);
            CASE(C);
            CASE(D);
            CASE(E);
            CASE(F);
            CASE(G);
            CASE(H);
            CASE(I);
            CASE(K);
            CASE(M);
            CASE(N);
            CASE(O);
            CASE(P);
            CASE(Q);
            CASE(R);
            CASE(S);
            CASE(T);
            CASE(V);
            CASE(W);
            CASE(Z);
            CASE(Period);
            CASE(Slash);
            CASE(Minus);
            CASE(Equal);
            CASE(AsciiCircum);
            CASE(Less);
            CASE(Greater);
            CASE(Space);
            CASE(Tab);
            CASE(Enter);
            CASE(Escape);
            CASE(Backspace);
            CASE(Delete);
            CASE(Left);
            CASE(Right);
            CASE(Up);
            CASE(Down);
            CASE(Home);
            CASE(End);
            CASE(PageUp);
            CASE(PageDown);
            CASE(Unknown);
        }
#undef CASE
        throw std::logic_error("Unknown Key");
    }
};

template <>
struct std::formatter<KeyPlace> : util::plain_formatter {
    auto format(const KeyPlace place, std::format_context &ctx) const
    {
#define CASE(v) case KeyPlace::v: return std::format_to(ctx.out(), "{}", #v)
        switch (place) {
            CASE(A);
            CASE(W);
            CASE(S);
            CASE(E);
            CASE(D);
            CASE(F);
            CASE(T);
            CASE(G);
            CASE(Y);
            CASE(H);
            CASE(U);
            CASE(J);
            CASE(K);
            CASE(O);
            CASE(L);
            CASE(P);
            CASE(Semicolon);
            CASE(Quote);
        }
#undef CASE
        throw std::logic_error("Unknown KeyPlace");
    }
};

template <>
struct std::formatter<KeyModifier> : util::plain_formatter {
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
