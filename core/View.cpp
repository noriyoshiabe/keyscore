#include "View.h"

#include "DrawContext.h"
#include "Event.h"
#include "Layout.h"
#include "Responder.h"
#include "Type.h"
#include "Util.h"
#include "Window.h"

#include <format>
#include <memory>
#include <string>

std::string View::name() const
{
    return "View";
}

std::string View::attributes() const
{
    return std::format("frame=\"{},{},{},{}\" offset=\"{},{}\"", frame.origin.x, frame.origin.y, frame.size.width, frame.size.height, offset.x, offset.y);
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

void View::setWindow(std::shared_ptr<Window> window)
{
    this->window = window;
    
    for (auto child : children) {
        child->setWindow(window);
    }
}

std::shared_ptr<Responder> View::nextResponder()
{
    if (auto next = parent.lock()) {
        return next;
    }
    return window.lock();
}

std::shared_ptr<View> View::hitTest(Point point, const Event &event)
{
    if (!frame.contains(point)) {
        return nullptr;
    }

    for (auto it = children.rbegin(); it != children.rend(); ++it) {
        auto child = *it;
        auto converted = convertPointFrom(point, *this);

        if (auto hit = child->hitTest(converted, event)) {
            return hit;
        }
    }

    return this->shared_from_this();
}

Point View::convertPointFrom(Point point, View &view)
{
    return point - view.frame.origin - view.offset;
}

std::string RootView::name() const
{
    return "RootView";
}

void RootView::measure()
{
    auto window = this->window.lock();
    if (!window) {
        return;
    }

    frame.size = window->sizeInEM;
}

void RootView::layoutSubviews()
{
    float y = frame.size.height;
    for (auto child : children) {
        y -= child->frame.size.height;
        child->frame.origin = { 0, y };
    }
}

void RootView::draw(DrawContext &dc)
{
}

std::string MeasureView::name() const
{
    return "MeasureView";
}

void MeasureView::measure()
{
    frame.size = layout->bBox.size();
}

void MeasureView::layoutSubviews()
{
    float y = frame.size.height;
    for (auto child : children) {
        y -= child->frame.size.height;
        child->frame.origin = { 0, y };
    }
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
    frame.size = layout->bBox.size();
    offset = { 0, layout->baseline() };
}

void StaffView::layoutSubviews()
{
    for (auto child : children) {
        child->frame.origin = child->layout->bBox.SW;
    }
}

void StaffView::draw(DrawContext &dc)
{
    dc.save();

    dc.setStrokeWidth(layout->ctx->staffLineThickness());

    dc.strokeLine({ 0, -1 }, { frame.size.width, -1 });
    dc.strokeLine({ 0,  0 }, { frame.size.width,  0 });
    dc.strokeLine({ 0,  1 }, { frame.size.width,  1 });
    dc.strokeLine({ 0,  2 }, { frame.size.width,  2 });
    dc.strokeLine({ 0,  3 }, { frame.size.width,  3 });

    dc.restore();
}

std::string TimeSignatureView::name() const
{
    return "TimeSignatureView";
}

void TimeSignatureView::measure()
{
    frame.size = layout->bBox.size();
    offset = { 0, layout->baseline() };
}

void TimeSignatureView::layoutSubviews()
{
}

void TimeSignatureView::draw(DrawContext &dc)
{
    auto timeSignatureLayout = layout->as<const TimeSignatureLayout>();
    dc.fillGlyphAt(timeSignatureLayout.glyphCount, { 0, 2 });
    dc.fillGlyphAt(timeSignatureLayout.glyphUnit, { 0, 0 });
}

std::string BarlineView::name() const
{
    return "BarlineView";
}

void BarlineView::measure()
{
    frame.size = layout->bBox.size();
    offset = { 0, layout->baseline() };
}

void BarlineView::layoutSubviews()
{
}

void BarlineView::draw(DrawContext &dc)
{
    auto barlineLayout = layout->as<const BarlineLayout>();

    dc.save();

    dc.setStrokeWidth(layout->ctx->thicknessForBarlineType(barlineLayout.barline->barline));
    dc.strokeLine({ 0, -1 }, { 0, 3 });

    dc.restore();
}

std::string ClefEventView::name() const
{
    return "ClefEventView";
}

void ClefEventView::measure()
{
    auto clefEventLayout = layout->as<const ClefEventLayout>();

    frame.size = layout->bBox.size();
    offset = { 0, layout->baseline() };
}

void ClefEventView::layoutSubviews()
{
}

void ClefEventView::draw(DrawContext &dc)
{
    auto clefEventLayout = layout->as<const ClefEventLayout>();
    dc.fillGlyphAt(clefEventLayout.glyph, { 0, 0 });
}

std::string NoteEventView::name() const
{
    return "NoteEventView";
}

void NoteEventView::measure()
{
    frame.size = layout->bBox.size();
    offset = { 0, layout->baseline() };
}

void NoteEventView::layoutSubviews()
{
    for (auto child : children) {
        child->frame.origin = child->layout->bBox.SW;
    }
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
    auto noteLayout = layout->as<const NoteLayout>();

    frame.size = layout->bBox.size();
    offset = { 0, layout->baseline() };
}

void NoteView::layoutSubviews()
{
}

void NoteView::draw(DrawContext &dc)
{
    auto noteLayout = layout->as<const NoteLayout>();

    dc.save();

    dc.fillGlyphAt(noteLayout.glyph, { 0, 0 });

    float ledgerLineLeft = noteLayout.glyph.bBox.SW.x - layout->ctx->font->engravingDefaults.legerLineExtension;
    float ledgerLineRight = noteLayout.glyph.bBox.NE.x + layout->ctx->font->engravingDefaults.legerLineExtension;

    dc.setStrokeWidth(layout->ctx->font->engravingDefaults.legerLineThickness);
    dc.strokeLine({ ledgerLineLeft, 0 }, { ledgerLineRight, 0 });

    dc.restore();
}

ID NoteView::targetID()
{
    // TODO
    return 1;
}
