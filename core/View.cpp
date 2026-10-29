#include "View.h"

#include "Document.h"
#include "DrawContext.h"
#include "Event.h"
#include "Layout.h"
#include "MusicFont.h"
#include "Responder.h"
#include "Type.h"
#include "Util.h"
#include "Window.h"

#include <algorithm>
#include <cstdlib>
#include <format>
#include <memory>
#include <optional>
#include <ranges>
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
    return false;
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
    auto maxHeight = std::ranges::max(children | std::views::transform([](auto &c) { return c->frame.size.height; }));
    auto maxBaseline = std::ranges::max(children | std::views::transform([](auto &c) { return c->layout->baseline(); }));

    // FIXME: Stems and flags are drawn outside the bounding boxes, so they would be cut off at the top.
    // Leave room for an up stem until the layout includes them.
    constexpr float TopMargin = 4;

    float x = 0;

    for (auto child : children) {
        auto y = frame.size.height - TopMargin - maxHeight + (maxBaseline - child->layout->baseline());
        child->frame.origin = {x, y};
        x += child->frame.size.width;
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
    for (auto child : children) {
        float y = frame.size.height - child->frame.size.height;
        child->frame.origin = {0, y};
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
    offset = {0, layout->baseline()};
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

    dc.strokeLine({0, -1}, {frame.size.width, -1});
    dc.strokeLine({0, 0}, {frame.size.width, 0});
    dc.strokeLine({0, 1}, {frame.size.width, 1});
    dc.strokeLine({0, 2}, {frame.size.width, 2});
    dc.strokeLine({0, 3}, {frame.size.width, 3});

    if (auto x = cursorX()) {
        dc.setStrokeWidth(0.2);
        dc.setStrokeColor(Color::blue());
        dc.strokeLine({*x, -2}, {*x, 4});
    }

    dc.restore();

    View::draw(dc);
}

std::optional<float> StaffView::cursorX() const
{
    auto &staffLayout = layout->as<StaffLayout>();
    auto &cursor = ctx->editor->cursor;
    if (staffLayout.partIndex != cursor.part || staffLayout.staffIndex != cursor.staff) {
        return std::nullopt;
    }

    // A cursor after the end of the piece is drawn at the end of the last measure.
    auto measureNumber = std::min(ctx->document->timeTable.measureForTime(cursor.time), ctx->document->measureCount());
    auto measureLayout = staffLayout.findAncestor<MeasureLayout>();
    if (measureLayout->measureNumber != measureNumber) {
        return std::nullopt;
    }

    // Just left of the note at the cursor time, or else of where the next note would start:
    // after the last clef, time signature or note before the cursor, including its spring.
    constexpr float Gap = 0.3;
    std::optional<float> x;
    for (auto &[key, alignment] : measureLayout->alignments) {
        if (key.first == cursor.time && key.second == AlignmentType::NoteEvent) {
            return alignment->x - Gap;
        }
        if (key.first <= cursor.time && key.second != AlignmentType::Barline) {
            x = alignment->x + alignment->width + alignment->margin.right + alignment->spring.right - Gap;
        }
    }
    return x;
}

std::string TimeSignatureView::name() const
{
    return "TimeSignatureView";
}

void TimeSignatureView::measure()
{
    frame.size = layout->bBox.size();
    offset = {0, layout->baseline()};
}

void TimeSignatureView::layoutSubviews()
{
}

void TimeSignatureView::draw(DrawContext &dc)
{
    auto layout = this->layout->as<TimeSignatureLayout>();

    dc.fillGlyphAt(layout.glyphCount, {0, 2});
    dc.fillGlyphAt(layout.glyphUnit, {0, 0});

    View::draw(dc);
}

bool TimeSignatureView::isSelected()
{
    return ctx->editor->selectedIDs.contains(target->id);
}

std::string BarlineView::name() const
{
    return "BarlineView";
}

void BarlineView::measure()
{
    frame.size = layout->bBox.size();
    offset = {0, layout->baseline()};
}

void BarlineView::layoutSubviews()
{
}

void BarlineView::draw(DrawContext &dc)
{
    auto layout = this->layout->as<BarlineLayout>();

    dc.save();

    auto thickness = layout.ctx->thicknessForBarlineType(layout.barline->barline);
    auto x = thickness / 2;
    auto capExtra = layout.ctx->staffLineThickness() / 2;

    dc.setStrokeWidth(thickness);
    dc.strokeLine({x, -1 - capExtra}, {x, 3 + capExtra});

    dc.restore();

    View::draw(dc);
}

bool BarlineView::isSelected()
{
    return ctx->editor->selectedIDs.contains(target->id);
}

std::string ClefEventView::name() const
{
    return "ClefEventView";
}

void ClefEventView::measure()
{
    frame.size = layout->bBox.size();
    offset = {0, layout->baseline()};
}

void ClefEventView::layoutSubviews()
{
}

void ClefEventView::draw(DrawContext &dc)
{
    auto layout = this->layout->as<ClefEventLayout>();

    dc.fillGlyphAt(layout.glyph, {0, 0});

    View::draw(dc);
}

bool ClefEventView::isSelected()
{
    return ctx->editor->selectedIDs.contains(target->id);
}

std::string NoteEventView::name() const
{
    return "NoteEventView";
}

void NoteEventView::measure()
{
    frame.size = layout->bBox.size();
    offset = {0, layout->baseline()};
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

bool NoteEventView::isSelected()
{
    return ctx->editor->selectedIDs.contains(target->id);
}

std::string NoteView::name() const
{
    return "NoteView";
}

void NoteView::measure()
{
    frame.size = layout->bBox.size();
    offset = {0, layout->baseline()};
}

void NoteView::layoutSubviews()
{
}

void NoteView::draw(DrawContext &dc)
{
    auto layout = this->layout->as<NoteLayout>();

    dc.save();

    dc.fillGlyphAt(layout.glyph, {0, 0});

    // The staff lines are at the even staff positions from -4 to 4.
    // Ledger lines continue them outward, up to the note.
    if (std::abs(layout.staffPosition) >= 6) {
        float ledgerLineLeft = layout.glyph.bBox.SW.x - layout.ctx->legerLineExtension();
        float ledgerLineRight = layout.glyph.bBox.NE.x + layout.ctx->legerLineExtension();
        int direction = layout.staffPosition > 0 ? 1 : -1;

        dc.setStrokeWidth(layout.ctx->legerLineThickness());
        for (int position = 6 * direction; std::abs(position) <= std::abs(layout.staffPosition); position += 2 * direction) {
            float y = (position - layout.staffPosition) * 0.5;
            dc.strokeLine({ledgerLineLeft, y}, {ledgerLineRight, y});
        }
    }

    // PROVISIONAL: Stem is always up with a fixed length of 3.5 staff spaces, drawn in the view.
    // Should move to the layout and follow stem direction, beams and SMuFL engraving defaults.
    auto noteEvent = target->parent.lock();
    if (noteEvent) {
        switch (noteEvent->duration.base) {
        case NoteValueBase::half:
            {
                dc.setStrokeWidth(layout.ctx->stemThickness());
                float stemX = layout.ctx->font->glyphsWithAnchors.noteheadHalf.stemUpSE.x - layout.ctx->stemThickness() / 2;
                float bottom = layout.ctx->font->glyphsWithAnchors.noteheadHalf.stemUpSE.y;
                float top = bottom + 3.5;
                dc.strokeLine({stemX, top}, {stemX, bottom});
            }
            break;
        case NoteValueBase::quarter:
        case NoteValueBase::eighth:
            {
                dc.setStrokeWidth(layout.ctx->stemThickness());
                float stemX = layout.ctx->font->glyphsWithAnchors.noteheadBlack.stemUpSE.x - layout.ctx->stemThickness() / 2;
                float bottom = layout.ctx->font->glyphsWithAnchors.noteheadBlack.stemUpSE.y;
                float top = bottom + 3.5;
                dc.strokeLine({stemX, top}, {stemX, bottom});

                switch (noteEvent->duration.base) {
                case NoteValueBase::eighth:
                    {
                        auto glyph = layout.ctx->font->glyphs.at(GlyphID::flag8thUp);
                        float flagX = layout.ctx->font->glyphsWithAnchors.flag8thUp.stemUpNW.x + stemX - layout.ctx->stemThickness() / 2;
                        float flagY = layout.ctx->font->glyphsWithAnchors.flag8thUp.stemUpNW.y + top;
                        dc.fillGlyphAt(glyph, {flagX, flagY});
                    }
                    break;
                default:
                    break;
                }
            }
            break;
        default:
            break;
        }
    }

    dc.restore();

    View::draw(dc);
}

bool NoteView::isSelected()
{
    return ctx->editor->selectedIDs.contains(target->id);
}
