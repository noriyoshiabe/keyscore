#include "Layout.h"

std::string Layout::name() const
{
    return "Layout";
}

std::string Layout::attributes() const
{
    return "";
}

std::string Layout::description() const
{
    auto b = util::indent_string_builder();

    auto attrs = attributes();
    attrs = attrs.empty() ? attrs : " " + attrs;

    b.appendln("<{}{}{}>", name(), attrs, children.empty() ? "/" : "");
    b.indent([&]() {
        for (auto child : children) {
            b.appendln("{}", child->description());
        }
    });

    if (!children.empty()) {
        b.appendln("</{}>", name());
    }

    return b.str();
}

std::string MeasureLayout::name() const
{
    return "MeasureLayout";
}

std::string TimeSignatureLayout::name() const
{
    return "TimeSignatureLayout";
}

std::string BarlineLayout::name() const
{
    return "BarlineLayout";
}

std::string StaffLayout::name() const
{
    return "StaffLayout";
}

std::string ClefEventLayout::name() const
{
    return "ClefEventLayout";
}

std::string NoteEventLayout::name() const
{
    return "NoteEventLayout";
}

std::string NoteLayout::name() const
{
    return "NoteLayout";
}
