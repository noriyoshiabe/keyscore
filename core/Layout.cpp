#include "Layout.h"

#include "Document.h"
#include "Util.h"

#include <algorithm>
#include <format>
#include <functional>
#include <memory>
#include <ranges>
#include <string>

std::string Layout::name() const
{
    return "Layout";
}

std::string Layout::attributes() const
{
    return alignment ? std::format("x=\"{}\" width=\"{}\"", alignment->x, alignment->width) : "";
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

void MeasureLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

float MeasureLayout::minWidth() const
{
    if (alignments.empty()) {
        return 0;
    }

    auto lastAlignment = alignments.rbegin()->second;
    return lastAlignment.x;
}

std::string StaffLayout::name() const
{
    return "StaffLayout";
}

void StaffLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

std::string TimeSignatureLayout::name() const
{
    return "TimeSignatureLayout";
}

void TimeSignatureLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

float TimeSignatureLayout::minWidth() const
{
    return std::max(glyphCount->bBox.width(), glyphUnit->bBox.width());
}

std::string BarlineLayout::name() const
{
    return "BarlineLayout";
}
void BarlineLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

float BarlineLayout::minWidth() const
{
    return ctx->thicknessForBarlineType(barline->barline);
}

std::string ClefEventLayout::name() const
{
    return "ClefEventLayout";
}

void ClefEventLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

float ClefEventLayout::minWidth() const
{
    return glyph->bBox.width();
}

std::string NoteEventLayout::name() const
{
    return "NoteEventLayout";
}

void NoteEventLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

float NoteEventLayout::minWidth() const
{
    auto widths = children | std::views::transform(&Layout::minWidth);
    return std::ranges::max(widths);
}

std::string NoteLayout::name() const
{
    return "NoteLayout";
}

void NoteLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

float NoteLayout::minWidth() const
{
    return glyph->bBox.width();
}

float NoteLayout::baseline() const
{
    return -glyph->bBox.SW.y;
}
