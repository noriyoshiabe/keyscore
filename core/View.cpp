#include "View.h"

#include "Document.h"
#include "DrawContext.h"
#include "Event.h"
#include "Layout.h"
#include "Responder.h"
#include "Type.h"
#include "Util.h"
#include "Window.h"

#include <algorithm>
#include <format>
#include <memory>
#include <optional>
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

void View::measure()
{
    frame.size = layout->bBox.size();
    offset = {-layout->bBox.SW.x, -layout->bBox.SW.y};
}

void View::layoutSubviews()
{
    for (auto child : children) {
        child->frame.origin = child->layout->position + child->layout->bBox.SW;
    }
}

void View::draw(DrawContext &dc)
{
    if (layout) {
        layout->draw(dc);
    }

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

std::string PageView::name() const
{
    return "PageView";
}

std::string SystemView::name() const
{
    return "SystemView";
}

std::string MeasureView::name() const
{
    return "MeasureView";
}

std::string StaffView::name() const
{
    return "StaffView";
}

void StaffView::draw(DrawContext &dc)
{
    View::draw(dc);

    if (auto x = cursorX()) {
        dc.save();
        dc.setStrokeWidth(0.2);
        dc.setStrokeColor(Color::blue());
        dc.strokeLine({*x, -2}, {*x, 4});
        dc.restore();
    }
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
    if (!measureLayout || measureLayout->measureNumber != measureNumber) {
        return std::nullopt;
    }

    // Just left of the note at the cursor time, or else of where the next note would start:
    // after the last clef, time signature or note before the cursor, including its spring.
    constexpr float Gap = 0.3;
    auto time = cursor.time - ctx->document->timeTable.timeForMeasure(measureNumber);
    std::optional<float> x;
    for (auto &[key, alignment] : measureLayout->alignments) {
        if (key.first == time && key.second == AlignmentType::NoteEvent) {
            return alignment->x - Gap;
        }
        if (key.first <= time && key.second != AlignmentType::Barline) {
            x = alignment->x + alignment->width + alignment->margin.right + alignment->spring.right * measureLayout->springFactor - Gap;
        }
    }
    return x;
}

std::string ElementView::name() const
{
    return "ElementView";
}

void ElementView::measure()
{
    frame.size = layout->bBox.size();
    auto &element = layout->as<ElementLayout>();
    offset = {element.leftBearing(), element.baseline()};
}

ID ElementView::modelID() const
{
    return layout->as<ElementLayout>().modelID();
}

bool ElementView::isSelected()
{
    return ctx->editor->selectedIDs.contains(modelID());
}
