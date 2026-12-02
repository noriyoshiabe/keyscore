#include "Window.h"

#include "Action.h"
#include "Controller.h"
#include "DrawContext.h"
#include "Event.h"
#include "LayoutInflater.h"
#include "Type.h"
#include "Util.h"
#include "View.h"

#include <algorithm>
#include <memory>
#include <string>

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

void Window::layout()
{
    auto layout = layoutInflater->inflate(pageFormat);
    rootView = viewInflater->inflate(layout);
    rootView->setWindow(std::static_pointer_cast<Window>(shared_from_this()));

    visitMeasure(*rootView);
    visitLayout(*rootView);
    // The pages can be fewer than before.
    scrollTo(top);

    util::debugln("{}", description());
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
