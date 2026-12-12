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
#include <string_view>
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

// A base of the std::formatter specializations that take no format spec, so that they only define `format`:
//
//     template <>
//     struct std::formatter<Pitch> : util::plain_formatter {
//         auto format(const Pitch &pitch, std::format_context &ctx) const;
//     };
struct plain_formatter {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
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

// What debug output is about. The environment variable KEYSCORE_DEBUG names the categories to print, such as `input,edit`, or `all`.
enum class debug_category {
    // Key and mouse events, and the actions of keys.
    input,
    // Commands as they are executed, undone and redone, and the changes to an open chord.
    edit,
    // The document, the layout plan and the layout and view trees, on every layout.
    layout,
    // The MNX of a file that is read.
    mnx,
};

// The categories that `names` gives, separated by commas. Unknown names are skipped.
std::vector<debug_category> parse_debug_categories(std::string_view names);

// `util::debugln(category, fmt, args...)` prints a line to stderr in debug builds, when KEYSCORE_DEBUG names the category.
// It is a macro, so that the arguments are not evaluated when nothing is printed, as a tree dump of a large score would be costly.
// The `util::` that the caller writes qualifies the first name that it expands to.
#ifndef NDEBUG
bool debug_enabled(debug_category category);

template <typename... Args>
void debug_print(std::format_string<Args...> fmt, Args &&...args)
{
    std::println(stderr, "{}", std::format(fmt, std::forward<Args>(args)...));
}
#define debugln(category, ...) debug_enabled(category) ? ::util::debug_print(__VA_ARGS__) : void()
#else
constexpr int nop(...)
{
    return 0;
}
#define debugln(...) nop(sizeof(::util::nop(__VA_ARGS__)))
#endif

}
