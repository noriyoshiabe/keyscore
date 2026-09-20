#include "View.h"

#include "DrawContext.h"
#include "Util.h"

#include <format>
#include <memory>
#include <string>

std::string View::name() const
{
    return "View";
}

std::string View::attributes() const
{
    return std::format("frame=\"{},{},{},{}\"", frame.origin.x, frame.origin.y, frame.size.width, frame.size.height);
}

std::string View::description() const
{
    auto b = util::indent_string_builder();

    b.appendln("<{} {}{}>", name(), attributes(), children.empty() ? "/" : "");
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

std::string MeasureView::name() const
{
    return "MeasureView";
}

void MeasureView::measure()
{
    frame.size = layoutRef->bBox.size();
}

void MeasureView::layout()
{
    frame.origin = layoutRef->bBox.SW;
}

void MeasureView::draw(DrawContext &dc)
{
}

std::string StaffView::name() const
{
    return "StaffView";
}

void StaffView::measure()
{
    frame.size = layoutRef->bBox.size();
}

void StaffView::draw(DrawContext &dc)
{
    dc.save();
    dc.translate(frame.origin.x, 0); // XXX

    dc.setStrokeWidth(layoutRef->ctx->font->engravingDefaults.staffLineThickness);

    dc.strokeLine(0, -1, frame.size.width - 0.16, -1); // XXX
    dc.strokeLine(0, 0, frame.size.width, 0);
    dc.strokeLine(0, 1, frame.size.width, 1);
    dc.strokeLine(0, 2, frame.size.width, 2);
    dc.strokeLine(0, 3, frame.size.width, 3);

    dc.restore(); // XXX
}

void StaffView::layout()
{
    frame.origin = layoutRef->bBox.SW;
}

std::string TimeSignatureView::name() const
{
    return "TimeSignatureView";
}

void TimeSignatureView::measure()
{
    frame.size = layoutRef->bBox.size();
}

void TimeSignatureView::layout()
{
    frame.origin = layoutRef->bBox.SW;
}

void TimeSignatureView::draw(DrawContext &dc)
{
    dc.save();
    dc.translate(0, 1);

    dc.fillGlyphAt(*layoutRef->glyphCount, 0, 2);
    dc.fillGlyphAt(*layoutRef->glyphUnit, 0, 0);

    dc.restore();
}

std::string BarlineView::name() const
{
    return "BarlineView";
}

void BarlineView::measure()
{
    frame.size = layoutRef->bBox.size();
}

void BarlineView::layout()
{
    frame.origin = layoutRef->bBox.SW;
}

void BarlineView::draw(DrawContext &dc)
{
    dc.save();
    dc.translate(0, 1);

    dc.setStrokeWidth(layoutRef->ctx->thicknessForBarlineType(layoutRef->barline->barline));
    dc.strokeLine(0, -1, 0, 3);

    dc.restore();
}

std::string ClefEventView::name() const
{
    return "ClefEventView";
}

void ClefEventView::measure()
{
    frame.size = layoutRef->bBox.size();
}

void ClefEventView::layout()
{
    frame.origin = layoutRef->bBox.SW;
}

void ClefEventView::draw(DrawContext &dc)
{
    dc.save();
    dc.translate(0, -layoutRef->glyph->bBox.SW.y);

    dc.fillGlyphAt(*layoutRef->glyph, 0, 0);

    dc.restore();
}

std::string NoteEventView::name() const
{
    return "NoteEventView";
}

void NoteEventView::measure()
{
    frame.size = layoutRef->bBox.size();
}

void NoteEventView::layout()
{
    frame.origin = layoutRef->bBox.SW;
}

void NoteEventView::draw(DrawContext &dc)
{
}

std::string NoteView::name() const
{
    return "NoteView";
}

void NoteView::measure()
{
    frame.size = layoutRef->bBox.size();
}

void NoteView::layout()
{
    frame.origin = layoutRef->bBox.SW;
}

void NoteView::draw(DrawContext &dc)
{
    dc.save();

    dc.translate(0, -layoutRef->ctx->yForPitch(layoutRef->note->pitch) + 1); // XXX

    dc.fillGlyphAt(*layoutRef->glyph, 0, 0);

    float ledgerLineLeft = layoutRef->glyph->bBox.SW.x - layoutRef->ctx->font->engravingDefaults.legerLineExtension;
    float ledgerLineRight = layoutRef->glyph->bBox.NE.x + layoutRef->ctx->font->engravingDefaults.legerLineExtension;

    dc.setStrokeWidth(layoutRef->ctx->font->engravingDefaults.legerLineThickness);
    dc.strokeLine(ledgerLineLeft, 0, ledgerLineRight, 0);

    dc.restore();
}
