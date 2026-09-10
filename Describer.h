#pragma once

#include <format>
#include <functional>

class Describer {
protected:
    template <typename... Args>
    void println(std::format_string<Args...> fmt, Args && ...args) {
        std::string str = std::format(fmt, std::forward<Args>(args)...);
        _result += std::format("{:{}}{}\n", "", _indent, str);
    }

    void indent(const std::function<void()>& action) {
        _indent += 2;
        action();
        _indent -= 2;
    }

    void deindent(const std::function<void()>& action) {
        _indent -= 2;
        action();
        _indent += 2;
    }

    std::string result() {
        return std::move(_result);
    }

private:
    int _indent = 0;
    std::string _result;
};
