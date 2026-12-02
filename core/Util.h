#pragma once

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <format>
#include <functional>
#include <print>
#include <ranges>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace util {

// A path as UTF-8, for messages.
// `std::filesystem::path::string` gives the code page of the system on Windows, which may not hold every character.
inline std::string utf8(const std::filesystem::path &path)
{
    auto text = path.u8string();
    return std::string(text.begin(), text.end());
}

template <class... Ts>
struct overloaded : Ts... {
    using Ts::operator()...;
};
template <class... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

template <typename F>
struct scope_guard {
    F func;
    ~scope_guard() { func(); }
};
template <typename F>
auto scope_exit(F &&func)
{
    return scope_guard<std::decay_t<F>>{std::forward<F>(func)};
}

inline constexpr auto enumerate = [](auto &&range) {
    return std::views::zip(std::views::iota(0), std::forward<decltype(range)>(range));
};

constexpr uint32_t fnv1a(const char *str, uint32_t h = 2166136261u)
{
    return !*str ? h : fnv1a(str + 1, (h ^ uint32_t(*str)) * 16777619u);
}

std::string join(const std::vector<std::string> &strings, const std::string &delimiter);

class typecast {
public:
    virtual ~typecast() = default;

    template <typename T>
    constexpr bool is() const noexcept { return typeid(*this) == typeid(T); }

    template <typename T>
    T &as() noexcept { return *static_cast<T *>(this); }

    template <typename T>
    T *cast() noexcept { return is<T>() ? &as<T>() : nullptr; }

    template <typename T>
    const T &as() const noexcept { return *static_cast<const T *>(this); }

    template <typename T>
    const T *cast() const noexcept { return is<T>() ? &as<T>() : nullptr; }
};

class indent_string_builder {
public:
    template <typename... Args>
    void appendln(std::format_string<Args...> fmt, Args &&...args)
    {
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

template <typename... Args>
std::runtime_error runtime_error(std::format_string<Args...> fmt, Args &&...args)
{
    return std::runtime_error(std::format(fmt, std::forward<Args>(args)...));
}

#ifndef NDEBUG
template <typename... Args>
inline void debugln(std::format_string<Args...> fmt, Args &&...args)
{
    std::println(stderr, "{}", std::format(fmt, std::forward<Args>(args)...));
}
#else
constexpr int nop(...)
{
    return 0;
}
#define debugln(...) nop(sizeof(::util::nop(__VA_ARGS__)))
#endif

}
