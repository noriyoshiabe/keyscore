#include "Util.h"

#include <format>
#include <functional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>

namespace util {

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

}
