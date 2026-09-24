#pragma once

#include <cstdio>
#include <format>
#include <functional>
#include <print>
#include <ranges>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace util {

template<class... Ts> struct overloaded : Ts... { using Ts::operator()...; };
template<class... Ts> overloaded(Ts...) -> overloaded<Ts...>;

template <typename F> struct scope_guard { F func; ~scope_guard() { func(); } };
template <typename F> auto scope_exit(F &&func) { return scope_guard<std::decay_t<F>>{std::forward<F>(func)}; }

inline constexpr auto enumerate = [](auto &&range) {
    return std::views::zip(std::views::iota(0), std::forward<decltype(range)>(range));
};

std::string join(const std::vector<std::string> &strings, const std::string &delimiter);

class indent_string_builder {
public:
    template <typename... Args>
    void appendln(std::format_string<Args...> fmt, Args &&...args) {
        _appendln(std::format(fmt, std::forward<Args>(args)...));
    }
    std::string str(bool remove_trailing_newline = true);

    void indent(const std::function<void()> &func);
    void list(const std::function<void()> &func, char bullet = '-');

private:
    int _indent = 0;
    std::string buffer;
    bool ignore_once = false;

    void _appendln(const std::string &str);
};

#ifndef NDEBUG
template <typename... Args>
inline void debugln(std::format_string<Args...> fmt, Args &&...args) {
    std::println(stderr, "{}", std::format(fmt, std::forward<Args>(args)...));
}
#else
constexpr int nop(...) { return 0; }
#define debugln(...) nop(sizeof(::util::nop(__VA_ARGS__)))
#endif

}
