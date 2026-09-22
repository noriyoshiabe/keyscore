#pragma once

#include "Type.h"

#include <format>

class Command {
public:
    virtual ~Command() = default;
};

class SelectCommand : public Command {
public:
    SelectCommand(ID targetID) : targetID(targetID) {}
    ID targetID;
};

template <>
struct std::formatter<SelectCommand> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &cmd, std::format_context &ctx) const {
        return std::format_to(ctx.out(), "SelectCommand(targetID={})", cmd.targetID);
    }
};
