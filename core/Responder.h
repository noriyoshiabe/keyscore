#pragma once

#include <functional>
#include <memory>

class Action;

class Responder {
public:
    virtual std::shared_ptr<Responder> nextResponder();
    virtual std::function<void(Responder &, Action &)> requestAction(Action &action);

    template<typename T>
    constexpr bool is() const noexcept { return typeid(*this) == typeid(T); }

    template<typename T>
    constexpr T &as() noexcept { return *static_cast<T *>(this); }
};
