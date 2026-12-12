#include "Util.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <format>
#include <functional>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace util {

std::string join(const std::vector<std::string> &strings, const std::string &delimiter)
{
    std::ostringstream oss;
    for (size_t i = 0; i < strings.size(); ++i) {
        if (i != 0) {
            oss << delimiter;
        }
        oss << strings[i];
    }
    return oss.str();
}

void indent_string_builder::_appendln(const std::string &str)
{
    auto lines_view = str | std::views::split('\n');

    for (auto &&ref : lines_view) {
        std::string_view line(ref.begin(), ref.end());

        if (ignore_once) {
            buffer += std::format("{}\n", line);
            ignore_once = false;
        }
        else {
            buffer += std::format("{:{}}{}\n", "", _indent, line);
        }
    }
}

std::string indent_string_builder::str(bool remove_trailing_newline)
{
    if (remove_trailing_newline) {
        if (!buffer.empty() && buffer.back() == '\n') {
            buffer.pop_back();
        }
    }
    return std::move(buffer);
}

void indent_string_builder::indent(const std::function<void()> &func)
{
    _indent += 2;
    func();
    _indent -= 2;
}

void indent_string_builder::list(const std::function<void()> &func, char bullet)
{
    buffer += std::format("{:{}}{} ", "", _indent, bullet);
    ignore_once = true;

    indent([&]() {
        func();
    });
}

std::vector<debug_category> parse_debug_categories(std::string_view names)
{
    static constexpr std::pair<std::string_view, debug_category> Names[] = {
        {"input", debug_category::input},
        {"edit", debug_category::edit},
        {"layout", debug_category::layout},
        {"mnx", debug_category::mnx},
    };

    std::vector<debug_category> categories;
    for (auto &&part : names | std::views::split(',')) {
        std::string_view name(part.begin(), part.end());
        for (auto &[known, category] : Names) {
            if (name == "all" || name == known) {
                categories.push_back(category);
            }
        }
    }
    return categories;
}

#ifndef NDEBUG
bool debug_enabled(debug_category category)
{
    static const auto categories = []() {
#ifdef _MSC_VER
#pragma warning(suppress : 4996)
#endif
        auto names = std::getenv("KEYSCORE_DEBUG");
        return parse_debug_categories(names ? names : "");
    }();
    return std::ranges::contains(categories, category);
}
#endif

}
