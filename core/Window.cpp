#include "Window.h"

#include "Action.h"
#include "Controller.h"
#include "DrawContext.h"
#include "Event.h"
#include "Layout.h"
#include "LayoutInflater.h"
#include "Type.h"
#include "Util.h"
#include "View.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace {

// The gray between the pages and around them, when they are shown as paper.
constexpr Color PaperGround = {0.85, 0.85, 0.85, 1};

}

void Window::setWindowSize(Size sizeInPixel)
{
    this->sizeInPixel = sizeInPixel;
    pixelPerEM = sizeInPixel.width / (pageFormat.size.width + paperGap() * 2);
    scrollTo(top);
}

float Window::scrollTop() const
{
    return top;
}

void Window::scrollTo(float top)
{
    this->top = std::clamp(top, 0.0f, std::max(0.0f, contentHeight() - viewportHeight()));
}

float Window::contentHeight() const
{
    if (!rootView) {
        return 0;
    }
    return rootView->frame.size.height + paperGap() * 2;
}

float Window::viewportHeight() const
{
    return sizeInPixel.height / pixelPerEM;
}

float Window::paperGap() const
{
    // The same gap as between two pages.
    return showsPaper ? LayoutInflater::PageGap : 0;
}

Point Window::viewportOrigin() const
{
    return {-paperGap(), pageFormat.size.height + paperGap() - top};
}

Rect Window::visibleRect() const
{
    auto origin = viewportOrigin();
    auto size = sizeInPixel / pixelPerEM;
    return {{origin.x, origin.y - size.height}, size};
}

namespace {

std::optional<Rect> findCursor(const View &view, Point origin)
{
    origin += view.frame.origin + view.offset;
    if (view.is<StaffView>()) {
        auto &staffView = view.as<StaffView>();
        if (auto x = staffView.cursorX()) {
            return Rect{{origin.x + *x, origin.y + staffView.cursorBottom()}, {0, staffView.cursorTop() - staffView.cursorBottom()}};
        }
    }
    for (auto &child : view.children) {
        if (auto rect = findCursor(*child, origin)) {
            return rect;
        }
    }
    return std::nullopt;
}

// How far `value` is outside the range from `min` to `max`.
float distanceTo(float value, float min, float max)
{
    return std::max({min - value, value - max, 0.0f});
}

}

std::optional<Rect> Window::cursorRect() const
{
    if (!rootView) {
        return std::nullopt;
    }
    return findCursor(*rootView, {0, 0});
}

void Window::revealCursor()
{
    auto rect = cursorRect();
    if (!rect) {
        return;
    }

    // The stems of the notes reach about this far out of a system.
    constexpr float Room = 4;

    // The system of the cursor owns the page up to the middle of the gaps to the systems next to it, and to the edge of the page past the first and the last.
    // Showing it shows every staff of the system with its stems, and the top of the page at the first system.
    // Past the last system it shows no more than the margin of the page, so that an empty end of the page does not push the system to the top of the window.
    // At the top of the page it also shows the gap above, so that the edge of the paper is seen.
    auto reach = pageFormat.margin + Room + paperGap();
    auto y = rect->center().y;
    std::optional<std::pair<float, float>> shown;
    for (auto &page : rootView->children) {
        if (y < page->frame.minY() || page->frame.maxY() < y) {
            continue;
        }
        auto &systems = page->children;
        auto origin = page->frame.origin + page->offset;
        auto systemTop = [&](size_t i) { return origin.y + systems[i]->frame.maxY(); };
        auto systemBottom = [&](size_t i) { return origin.y + systems[i]->frame.minY(); };
        for (size_t i = 0; i < systems.size(); ++i) {
            auto top = std::min(i == 0 ? page->frame.maxY() + paperGap() : (systemTop(i) + systemBottom(i - 1)) / 2, systemTop(i) + reach);
            auto bottom = std::max(i + 1 == systems.size() ? page->frame.minY() : (systemBottom(i) + systemTop(i + 1)) / 2, systemBottom(i) - reach);
            if (bottom <= y && y <= top) {
                shown = {bottom, top};
            }
        }
    }
    // A system higher than the window shows the cursor with the room for the stems around it.
    if (!shown || viewportHeight() < shown->second - shown->first) {
        shown = {rect->minY() - Room, rect->maxY() + Room};
    }

    auto [shownBottom, shownTop] = *shown;
    auto visible = visibleRect();
    if (visible.maxY() < shownTop) {
        scrollTo(top + visible.maxY() - shownTop);
    }
    else if (shownBottom < visible.minY()) {
        scrollTo(top + visible.minY() - shownBottom);
    }
}

std::optional<int> Window::measureNear(Point point) const
{
    if (!rootView) {
        return std::nullopt;
    }

    const Layout *nearestSystem = nullptr;
    Point systemOrigin;
    float nearestDistance = 0;
    for (auto &page : rootView->layout->children) {
        for (auto &system : page->children) {
            auto origin = page->position + system->position;
            auto distance = distanceTo(point.y, origin.y + system->bBox.SW.y, origin.y + system->bBox.NE.y);
            if (!nearestSystem || distance < nearestDistance) {
                nearestSystem = system.get();
                systemOrigin = origin;
                nearestDistance = distance;
            }
        }
    }
    if (!nearestSystem) {
        return std::nullopt;
    }

    std::optional<int> nearestMeasure;
    for (auto &child : nearestSystem->children) {
        if (!child->is<MeasureLayout>()) {
            continue;
        }
        auto left = systemOrigin.x + child->position.x + child->bBox.SW.x;
        auto distance = distanceTo(point.x, left, left + child->bBox.width());
        if (!nearestMeasure || distance < nearestDistance) {
            nearestMeasure = child->as<MeasureLayout>().measureNumber;
            nearestDistance = distance;
        }
    }
    return nearestMeasure;
}

void Window::layout()
{
    auto layout = layoutInflater->inflate(pageFormat);
    rootView = viewInflater->inflate(layout);
    rootView->setWindow(std::static_pointer_cast<Window>(shared_from_this()));

    visitMeasure(*rootView);
    visitLayout(*rootView);
    // The pages can be fewer than before.
    scrollTo(top);

    util::debugln(util::debug_category::layout, "{}", description());
}

void Window::draw(DrawContext &dc)
{
    if (showsPaper) {
        dc.save();
        dc.setFillColor(PaperGround);
        dc.fillPath([&]() {
            dc.moveTo({0, 0});
            dc.lineTo({sizeInPixel.width, 0});
            dc.lineTo({sizeInPixel.width, sizeInPixel.height});
            dc.lineTo({0, sizeInPixel.height});
        });
        dc.restore();
    }

    dc.scale({pixelPerEM, -pixelPerEM});
    dc.translate(Point(0, 0) - viewportOrigin());

    // Only the pages in sight are drawn, so a long score draws as fast as a short one.
    // The root stands at the origin and draws nothing of its own.
    auto visible = visibleRect();
    for (auto &page : rootView->children) {
        if (page->frame.intersects(visible)) {
            visitDraw(*page, dc);
        }
    }
}

void Window::dispatchMouseDown(const MouseEvent &_event)
{
    auto event = transformMouseEvent(_event);
    util::debugln(util::debug_category::input, "{}", event.description());

    if (auto view = rootView->hitTest(event.point)) {
        auto cunsumer = view->dispatchEvent(event);

        if (auto handled = std::dynamic_pointer_cast<View>(cunsumer)) {
            pointingViews[event.button] = handled;
        }
    }
}

void Window::dispatchMouseUp(const MouseEvent &_event)
{
    auto event = transformMouseEvent(_event);
    util::debugln(util::debug_category::input, "{}", event.description());

    auto it = pointingViews.find(event.button);
    if (it != pointingViews.end()) {
        auto view = it->second;
        auto cunsumer = view->dispatchEvent(event);

        if (auto handled = std::dynamic_pointer_cast<View>(cunsumer)) {
            auto parent = handled->parent.lock();
            auto point = parent ? event.pointInView(*parent) : event.point;

            if (view->frame.contains(point)) {
                Action::send(*view, ActionClick);
            }
        }

        pointingViews.erase(it);
    }
}

void Window::dispatchKeyEvent(const KeyEvent &event)
{
    util::debugln(util::debug_category::input, "{}", event.description());
    // TODO first responder

    this->dispatchEvent(event);
}

std::shared_ptr<Responder> Window::nextResponder()
{
    return std::static_pointer_cast<Controller>(controller.lock());
}

void Window::visitMeasure(View &view)
{
    for (auto child : view.children) {
        visitMeasure(*child);
    }

    view.measure();
}

void Window::visitLayout(View &view)
{
    view.layoutSubviews();

    for (auto child : view.children) {
        visitLayout(*child);
    }
}

void Window::visitDraw(View &view, DrawContext &dc)
{
    dc.save();
    dc.translate(view.frame.origin + view.offset);

    view.draw(dc);

    for (auto child : view.children) {
        visitDraw(*child, dc);
    }

    dc.restore();
}

const MouseEvent Window::transformMouseEvent(const MouseEvent &event)
{
    auto point = event.point / Point(pixelPerEM, -pixelPerEM) + viewportOrigin();
    return MouseEvent(event.type, event.button, point);
}

std::string Window::description() const
{
    auto b = util::indent_string_builder();

    b.appendln("<Window sizeInPixel=\"{},{}\" pixelPerEM=\"{}\" scrollTop=\"{}\">", sizeInPixel.width, sizeInPixel.height, pixelPerEM, top);
    b.indent([&]() {
        b.appendln("{}", rootView->description());
    });
    b.appendln("</Window>");

    return b.str();
}
