#include "Layout.h"

#include "Document.h"
#include "Type.h"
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

void Layout::accept(Visitor &visitor)
{
}

float Layout::minWidth() const
{
    return 0;
}

Rect Layout::boundingRect() const
{
    return Rect{};
}

std::string MeasureLayout::name() const
{
    return "MeasureLayout";
}

void MeasureLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

Rect MeasureLayout::boundingRect() const
{
    auto rects = children | std::views::transform([](const auto &child) { return child->boundingRect(); });
    return std::ranges::fold_left(rects, Rect{}, std::bit_or<Rect>{});
}

std::string StaffLayout::name() const
{
    return "StaffLayout";
}

void StaffLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

Rect StaffLayout::boundingRect() const
{
    auto rects = children | std::views::transform([](const auto &child) { return child->boundingRect(); });
    return std::ranges::fold_left(rects, Rect{}, std::bit_or<Rect>{});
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
    auto glyphCount = ctx->glyphForTimeSigN(timeSignature->count);
    auto glyphUnit = ctx->glyphForTimeSigN(timeSignature->unit);

    return std::max(glyphCount.bBox.width(), glyphUnit.bBox.width());
}

Rect TimeSignatureLayout::boundingRect() const
{
    auto glyphCount = ctx->glyphForTimeSigN(timeSignature->count);
    auto glyphUnit = ctx->glyphForTimeSigN(timeSignature->unit);
    return (glyphCount.bBox.rect() + Point(0, 2) | glyphUnit.bBox.rect()) + Point(alignment->x, 0);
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

Rect BarlineLayout::boundingRect() const
{
    return {{alignment->x, -1}, {minWidth(), 4}};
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
    auto glyph = ctx->glyphFor(clefEvent->sign);
    return glyph.bBox.width();
}

Rect ClefEventLayout::boundingRect() const
{
    auto glyph = ctx->glyphFor(clefEvent->sign);
    return glyph.bBox.rect() + Point(alignment->x, clefEvent->staffPosition * 0.5 + 1);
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

Rect NoteEventLayout::boundingRect() const
{
    auto rects = children | std::views::transform([](const auto &child) { return child->boundingRect(); });
    return std::ranges::fold_left(rects, Rect{}, std::bit_or<Rect>{}) + Point(alignment->x, 0);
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
    auto _parent = parent.lock();
    if (!_parent) {
        return 0;
    }
    auto parentLayout = std::static_pointer_cast<NoteEventLayout>(_parent);
    auto glyph = ctx->glyphFor(parentLayout->noteEvent->duration.base);
    return glyph.bBox.width();
}

Rect NoteLayout::boundingRect() const
{
    auto _parent = parent.lock();
    if (!_parent) {
        return Rect{};
    }

    auto parentLayout = std::static_pointer_cast<NoteEventLayout>(_parent);
    auto glyph = ctx->glyphFor(parentLayout->noteEvent->duration.base);
    return glyph.bBox.rect() + Point(0, ctx->yForPitch(note->pitch));
}
