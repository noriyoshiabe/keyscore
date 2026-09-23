#pragma once

#include "Type.h"

#include <format>
#include <memory>

class Editor;

class Command {
public:
    virtual ~Command() = default;
    virtual void execute() = 0;
};

class SelectCommand : public Command {
public:
    SelectCommand(std::shared_ptr<Editor> editor, ID targetID) : editor(editor), targetID(targetID) {}
    ID targetID;

    std::shared_ptr<Editor> editor;
    void execute() override;
};

class DeselectCommand : public Command {
public:
    DeselectCommand(std::shared_ptr<Editor> editor) : editor(editor) {}

    std::shared_ptr<Editor> editor;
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
