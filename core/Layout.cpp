#include "Layout.h"

#include "Util.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <functional>
#include <memory>
#include <ranges>
#include <string>
#include <vector>

constexpr float DefaultMargin = 0.5;
constexpr float DefaultNoteSpacing = 4;
constexpr float SpacingFactor = 0.6;

std::string Layout::name() const
{
    return "Layout";
}

std::string Layout::attributes() const
{
    std::vector<std::string> attrs;
    attrs.push_back(std::format("SW=\"{},{}\" NE=\"{},{}\"", bBox.SW.x, bBox.SW.y, bBox.NE.x, bBox.NE.y));
    if (alignment) {
        attrs.push_back(std::format("x=\"{}\" width=\"{}\"", alignment->x, alignment->width));
    }
    return util::join(attrs, " ");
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
    return lastAlignment->x + lastAlignment->width;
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

ID TimeSignatureLayout::modelID() const
{
    return timeSignature->id;
}

AlignmentKey TimeSignatureLayout::alignmentKey() const
{
    return {timeSignature->time, AlignmentType::TimeSignature};
}

Margin TimeSignatureLayout::margin() const
{
    return {DefaultMargin, DefaultMargin};
}

void TimeSignatureLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

float TimeSignatureLayout::minWidth() const
{
    return std::max(glyphCount.bBox.width(), glyphUnit.bBox.width());
}

std::string BarlineLayout::name() const
{
    return "BarlineLayout";
}

ID BarlineLayout::modelID() const
{
    return barline->id;
}

// A barline closes its measure, so it is aligned at the start of the next measure.
AlignmentKey BarlineLayout::alignmentKey() const
{
    auto &timeTable = ctx->document->timeTable;
    auto measureNumber = timeTable.measureForTime(barline->time);
    return {timeTable.timeForMeasure(measureNumber + 1), AlignmentType::Barline};
}

Margin BarlineLayout::margin() const
{
    return {DefaultMargin, DefaultMargin};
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

ID ClefEventLayout::modelID() const
{
    return clefEvent->id;
}

AlignmentKey ClefEventLayout::alignmentKey() const
{
    return {clefEvent->time, AlignmentType::ClefEvent};
}

Margin ClefEventLayout::margin() const
{
    return {DefaultMargin, DefaultMargin};
}

void ClefEventLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

float ClefEventLayout::minWidth() const
{
    return glyph.bBox.width();
}

std::string NoteEventLayout::name() const
{
    return "NoteEventLayout";
}

ID NoteEventLayout::modelID() const
{
    return noteEvent->id;
}

AlignmentKey NoteEventLayout::alignmentKey() const
{
    return {noteEvent->time, AlignmentType::NoteEvent};
}

Margin NoteEventLayout::margin() const
{
    if (ctx->document->timeTable.timeInMeasure(noteEvent->time) == Fraction::zero()) {
        return {DefaultMargin * 2, 0};
    }
    return {};
}

Spring NoteEventLayout::spring() const
{
    return {0, DefaultNoteSpacing * std::pow(noteEvent->duration.time.toFloat(), SpacingFactor)};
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

ID NoteLayout::modelID() const
{
    return note->id;
}

AlignmentKey NoteLayout::alignmentKey() const
{
    return parent.lock()->as<NoteEventLayout>().alignmentKey();
}

void NoteLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

float NoteLayout::minWidth() const
{
    return glyph.bBox.width();
}

float NoteLayout::baseline() const
{
    return -glyph.bBox.SW.y;
}
