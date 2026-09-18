#include "Layout.h"
#include "Document.h"

void Layout::accept(Visitor &visitor)
{
}

float Layout::minWidth() const
{
    return 0;
}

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

void MeasureLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

std::string MeasureLayout::name() const
{
    return "MeasureLayout";
}

void StaffLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

std::string StaffLayout::name() const
{
    return "StaffLayout";
}

void TimeSignatureLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

float TimeSignatureLayout::minWidth() const
{
    auto glyphCount = ctx->glyphForTimeSigN(timeSignature->count);
    auto glyphUnit = ctx->glyphForTimeSigN(timeSignature->unit);

    return std::max(glyphCount.bBox.NE.x - glyphCount.bBox.SW.x,
            glyphUnit.bBox.NE.x - glyphUnit.bBox.SW.x);
}

std::string TimeSignatureLayout::name() const
{
    return "TimeSignatureLayout";
}

void BarlineLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

float BarlineLayout::minWidth() const
{
    switch (barline->barline) {
    case BarlineType::regular:
        return ctx->font->engravingDefaults.thinBarlineThickness;
    default:
        return 0;
    }
}

std::string BarlineLayout::name() const
{
    return "BarlineLayout";
}

void ClefEventLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

float ClefEventLayout::minWidth() const
{
    auto glyph = ctx->glyphFor(clefEvent->sign);
    return glyph.bBox.NE.x - glyph.bBox.SW.x;
}

std::string ClefEventLayout::name() const
{
    return "ClefEventLayout";
}

void NoteEventLayout::accept(Visitor &visitor)
{
    visitor.visit(*this);
}

float NoteEventLayout::minWidth() const
{
    auto glyph = ctx->glyphFor(noteEvent->duration.base);
    return glyph.bBox.NE.x - glyph.bBox.SW.x;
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
