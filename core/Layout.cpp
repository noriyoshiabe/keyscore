#include "Layout.h"

#include "Util.h"

#include <cmath>
#include <format>
#include <memory>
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

float MeasureLayout::width() const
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

void TimeSignatureLayout::measure()
{
    bBox = glyphCount.bBox + Point(0, 2) | glyphUnit.bBox;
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

void BarlineLayout::measure()
{
    bBox = {{0, -1}, {ctx->thicknessForBarlineType(barline->barline), 3}};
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

void ClefEventLayout::measure()
{
    bBox = glyph.bBox + Point(0, ctx->yForStaffPosition(clefEvent->staffPosition));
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

void NoteEventLayout::measure()
{
    bBox = {};
    for (auto &child : children) {
        auto &note = child->as<NoteLayout>();
        note.measure();
        bBox |= note.bBox;
    }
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

void NoteLayout::measure()
{
    bBox = glyph.bBox + Point(0, ctx->yForStaffPosition(staffPosition));
}

float NoteLayout::baseline() const
{
    return -glyph.bBox.SW.y;
}
