#pragma once

#include "Type.h"

#include <format>
#include <memory>

class Editor;

class Command {
public:
    virtual ~Command() = default;

    std::shared_ptr<Editor> editor;

    virtual void execute() = 0;
};

class SelectCommand : public Command {
public:
    ID targetID;
    void execute() override;
};

class DeselectCommand : public Command {
public:
    void execute() override;
};

template <>
struct std::formatter<SelectCommand> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const SelectCommand &cmd, std::format_context &ctx) const {
        return std::format_to(ctx.out(), "SelectCommand(targetID={})", cmd.targetID);
    }
};

template <>
struct std::formatter<DeselectCommand> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const DeselectCommand &cmd, std::format_context &ctx) const {
        return std::format_to(ctx.out(), "DeselectCommand()");
    }
};
