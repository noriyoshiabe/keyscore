#pragma once

#include <utility>

namespace util {
    template<class... Ts> struct overloaded : Ts... { using Ts::operator()...; };
    template<class... Ts> overloaded(Ts...) -> overloaded<Ts...>;

    template <typename F> struct ScopeGuard { F func; ~ScopeGuard() { func(); } };
    template <typename F> auto scope_exit(F&& func) { return ScopeGuard<std::decay_t<F>>{std::forward<F>(func)}; }
}
