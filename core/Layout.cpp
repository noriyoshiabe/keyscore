#include "Layout.h"

void Layout::accept(Visitor &visitor)
{
}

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

void MeasureLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

std::string MeasureLayout::name() const
{
    return "MeasureLayout";
}

void TimeSignatureLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

std::string TimeSignatureLayout::name() const
{
    return "TimeSignatureLayout";
}

void BarlineLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

std::string BarlineLayout::name() const
{
    return "BarlineLayout";
}

void StaffLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

std::string StaffLayout::name() const
{
    return "StaffLayout";
}

void ClefEventLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

std::string ClefEventLayout::name() const
{
    return "ClefEventLayout";
}

void NoteEventLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

std::string NoteEventLayout::name() const
{
    return "NoteEventLayout";
}

void NoteLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

std::string NoteLayout::name() const
{
    return "NoteLayout";
}
