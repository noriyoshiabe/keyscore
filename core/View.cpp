#include "View.h"

#include "Document.h"
#include "DrawContext.h"
#include "Event.h"
#include "Layout.h"
#include "Responder.h"
#include "Type.h"
#include "Util.h"
#include "ViewContext.h"
#include "Window.h"

#include <algorithm>
#include <format>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

// On a tab row, the line of the string of the cursor is drawn in the color of the cursor, in the measures from the chord that Shift with Up or Down acts on to the cursor.
// So the note that they move is on the line, also when the cursor stands at the start of the next measure.
bool showsCursorString(const StaffLayout &staffLayout, const ViewContext &ctx)
{
    auto &editor = *ctx.editor;
    auto &cursor = editor.cursor;
    if (staffLayout.row != StaffRow::Tab || staffLayout.partIndex != cursor.part || staffLayout.staffIndex != cursor.staff || editor.cursorRow() != StaffRow::Tab) {
        return false;
    }
    auto measureLayout = staffLayout.findAncestor<MeasureLayout>();
    if (!measureLayout) {
        return false;
    }

    auto &timeTable = ctx.document->timeTable;
    // A cursor after the end of the piece is in the last measure, as cursorX draws it.
    auto last = std::min(timeTable.measureForTime(cursor.time), ctx.document->measureCount());
    auto chord = editor.stringMoveChord();
    auto first = chord ? timeTable.measureForTime(chord->time) : last;
    return first <= measureLayout->measureNumber && measureLayout->measureNumber <= last;
}

// The x of the cursor in the coordinates of `staffLayout`, or none when the cursor is not in it.
std::optional<float> cursorX(const StaffLayout &staffLayout, const ViewContext &ctx)
{
    auto &cursor = ctx.editor->cursor;
    if (staffLayout.partIndex != cursor.part || staffLayout.staffIndex != cursor.staff || staffLayout.row != ctx.editor->cursorRow()) {
        return std::nullopt;
    }

    // A cursor after the end of the piece is drawn at the end of the last measure.
    auto measureNumber = std::min(ctx.document->timeTable.measureForTime(cursor.time), ctx.document->measureCount());
    auto measureLayout = staffLayout.findAncestor<MeasureLayout>();
    if (!measureLayout || measureLayout->measureNumber != measureNumber) {
        return std::nullopt;
    }

    // The cursor stands just left of the note or rest at its time, or of the barline at the end of the measure.
    // Between them, as after an eighth rest entered in a measure that is still drawn with a whole rest,
    // it stands by the time between the columns before and after, so that it is seen to move on every entry.
    constexpr float Gap = 0.3;
    auto time = cursor.time - ctx.document->timeTable.timeForMeasure(measureNumber);
    std::vector<std::pair<Fraction, float>> stops;
    std::optional<float> afterStart;
    for (auto &[key, alignment] : measureLayout->alignments) {
        if (key.second == AlignmentType::NoteEvent || key.second == AlignmentType::Barline) {
            if (stops.empty() || stops.back().first != key.first) {
                stops.emplace_back(key.first, alignment->x - Gap);
            }
        }
        // Where a note at the start would be: after the clef, key and time signature, with the space after them.
        else if (key.first == Fraction::zero()) {
            afterStart = alignment->x + alignment->width + alignment->margin.right + alignment->spaceAfter(measureLayout->distanceFactor) - Gap;
        }
    }

    auto after = std::ranges::find_if(stops, [&](auto &stop) { return time <= stop.first; });
    if (after == stops.end()) {
        return stops.empty() ? afterStart : std::optional(stops.back().second);
    }
    if (after->first == time) {
        return after->second;
    }
    if (after == stops.begin()) {
        return afterStart;
    }
    auto &[beforeTime, beforeX] = *std::prev(after);
    auto ratio = ((time - beforeTime) / (after->first - beforeTime)).toFloat();
    return beforeX + (after->second - beforeX) * ratio;
}

}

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

// The root covers every page, so that a click reaches all of them.
// It stands at the origin of the window, so its frame starts where its bounds do.
void RootView::measure()
{
    View::measure();
    frame.origin = layout->bBox.SW;
}

std::string PageView::name() const
{
    return "PageView";
}

void PageView::draw(DrawContext &dc)
{
    auto window = this->window.lock();
    if (window && window->showsPaper) {
        auto fillRect = [&](Rect rect) {
            dc.fillPath([&]() {
                dc.moveTo({rect.minX(), rect.minY()});
                dc.lineTo({rect.maxX(), rect.minY()});
                dc.lineTo({rect.maxX(), rect.maxY()});
                dc.lineTo({rect.minX(), rect.maxY()});
            });
        };

        constexpr float ShadowOffset = 0.2;
        auto sheet = frame.bounds() - offset;
        dc.save();
        dc.setFillColor({0, 0, 0, 0.2});
        fillRect(sheet + Point(ShadowOffset, -ShadowOffset));
        dc.setFillColor(Color::white());
        fillRect(sheet);
        dc.restore();
    }

    View::draw(dc);
}

std::string SystemView::name() const
{
    return "SystemView";
}

// While slur is on, a slur from the chord before the cursor to the cursor shows that the next chord joins it.
void SystemView::draw(DrawContext &dc)
{
    View::draw(dc);

    auto &editor = *ctx->editor;
    auto chord = editor.slur ? editor.chordBeforeCursor() : nullptr;
    if (!chord) {
        return;
    }

    // TODO: Show the slur when the chord is at the end of the line before.
    std::optional<Point> from;
    std::optional<float> to;
    bool above = false;
    for (auto &measure : layout->children) {
        for (auto &staff : measure->children) {
            auto offset = measure->position + staff->position;
            for (auto &child : staff->children) {
                if (child->is<NoteEventLayout>() && child->as<NoteEventLayout>().modelID() == chord->id) {
                    auto &noteEvent = child->as<NoteEventLayout>();
                    above = noteEvent.curvesAbove();
                    from = offset + noteEvent.slurPoint(above);
                }
            }
            if (auto x = cursorX(staff->as<StaffLayout>(), *ctx)) {
                to = offset.x + *x;
            }
        }
    }
    if (!from || !to || *to <= from->x) {
        return;
    }

    dc.save();
    dc.setFillColor(Color::blue());
    layout->as<SystemLayout>().drawSlur(dc, {*from, {*to, from->y}, above});
    dc.restore();
}

std::string MeasureView::name() const
{
    return "MeasureView";
}

std::string StaffView::name() const
{
    return "StaffView";
}

std::optional<float> StaffView::cursorX() const
{
    return ::cursorX(layout->as<StaffLayout>(), *ctx);
}

float StaffView::cursorBottom() const
{
    return layout->as<StaffLayout>().bottomLine() - 1;
}

float StaffView::cursorTop() const
{
    return layout->as<StaffLayout>().topLine() + 1;
}

void StaffView::draw(DrawContext &dc)
{
    View::draw(dc);

    dc.save();
    dc.setStrokeWidth(0.2);
    dc.setStrokeColor(Color::blue());
    auto &staffLayout = layout->as<StaffLayout>();
    if (showsCursorString(staffLayout, *ctx)) {
        staffLayout.drawString(dc, ctx->editor->cursorString());
    }
    if (auto x = cursorX()) {
        dc.strokeLine({*x, cursorBottom()}, {*x, cursorTop()});
    }
    dc.restore();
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
