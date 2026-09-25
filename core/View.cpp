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

void View::draw(DrawContext &dc)
{
    if (!isSelected()) {
        return;
    }

    dc.save();

    auto bounds = frame.bounds() - offset;
    dc.setStrokeWidth(0.1);
    dc.setStrokeColor(Color::red());
    dc.strokeRect(bounds);

    dc.restore();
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

std::shared_ptr<View> View::hitTest(Point point)
{
    if (!frame.contains(point)) {
        return nullptr;
    }

    for (auto it = children.rbegin(); it != children.rend(); ++it) {
        auto child = *it;
        auto converted = convertPointFrom(point, *this);

        if (auto hit = child->hitTest(converted)) {
            return hit;
        }
    }

    return std::static_pointer_cast<View>(this->shared_from_this());
}

Point View::convertPointFrom(Point point, View &view)
{
    return point - view.frame.origin - view.offset;
}

bool View::handleEvent(const Event &event)
{
    return event.is<MouseEvent>();
}

bool View::isSelected()
{
    auto targetID = this->targetID();
    return targetID && ctx->editor->selectedIDs.contains(targetID);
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
    View::draw(dc);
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
    View::draw(dc);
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

    View::draw(dc);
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

    View::draw(dc);
}

ID TimeSignatureView::targetID()
{
    auto layout = this->layout->as<const TimeSignatureLayout>();
    return layout.timeSignature->id;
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

    auto thickness = layout->ctx->thicknessForBarlineType(barlineLayout.barline->barline);
    auto x = thickness / 2;
    auto capExtra = layout->ctx->staffLineThickness() / 2;

    dc.setStrokeWidth(thickness);
    dc.strokeLine({ x, -1 - capExtra }, { x, 3 + capExtra });

    dc.restore();

    View::draw(dc);
}

ID BarlineView::targetID()
{
    auto layout = this->layout->as<const BarlineLayout>();
    return layout.barline->id;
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

    View::draw(dc);
}

ID ClefEventView::targetID()
{
    auto layout = this->layout->as<const ClefEventLayout>();
    return layout.clefEvent->id;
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
    View::draw(dc);
}

ID NoteEventView::targetID()
{
    auto layout = this->layout->as<const NoteEventLayout>();
    return layout.noteEvent->id;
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

    View::draw(dc);
}

ID NoteView::targetID()
{
    auto layout = this->layout->as<const NoteLayout>();
    return layout.note->id;
}
