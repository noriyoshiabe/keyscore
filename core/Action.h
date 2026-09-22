#pragma once

#include "Event.h"
#include "Type.h"

#include <cstddef>
#include <functional>
#include <string>

class Responder;

class Action {
public:
    virtual ~Action() = default;
    virtual std::string description() const = 0;

    static bool send(Responder &from, Action &action);

    template <typename T>
    static std::function<void(Responder &, Action &)> makeHandler(T *receiver, void (T::*fn)(Responder &, Action &)) {
        return [receiver, fn](Responder &from, Action &action) {
            (receiver->*fn)(from, action);
        };
    }

    template<typename T>
    constexpr bool is() const noexcept { return typeid(*this) == typeid(T); }
};

class ActionClick : public Action {
public:
    ActionClick(MouseButtonKind button, Point point) : button(button), point(point) {}

    MouseButtonKind button;
    Point point;

    std::string description() const override;
};
