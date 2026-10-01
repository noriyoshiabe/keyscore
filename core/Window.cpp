#include "Window.h"

#include "Action.h"
#include "Event.h"
#include "Controller.h"
#include "DrawContext.h"
#include "Event.h"
#include "Type.h"
#include "Util.h"
#include "View.h"

#include <memory>
#include <string>

void Window::setWindowSize(Size sizeInPixel)
{
    this->sizeInPixel = sizeInPixel;

    sizeInEM = sizeInPixel / pixelPerEM;
}

void Window::layout()
{
    auto layout = layoutInflater->inflate();
    rootView = viewInflater->inflate(*layout);
    rootView->setWindow(std::static_pointer_cast<Window>(shared_from_this()));

    visitMeasure(*rootView);
    visitLayout(*rootView);

    util::debugln("{}", description());
}

void Window::draw(DrawContext &dc)
{
    dc.translate({ 0, sizeInPixel.height });
    dc.scale({ pixelPerEM, -pixelPerEM });
    visitDraw(*rootView, dc);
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

void Window::dispatchKeyDown(const KeyEvent &event)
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

void Window::visitDraw(View &view, DrawContext &dc) {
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
    auto point = event.point;
    point -= Point(0, sizeInPixel.height);
    point /= Point(pixelPerEM, -pixelPerEM);
    return MouseEvent(event.type, event.button, point);
}

std::string Window::description() const
{
    auto b = util::indent_string_builder();

    b.appendln("<Window sizeInPixel=\"{},{}\" sizeInEM=\"{},{}\" pixelPerEM=\"{}\">", sizeInPixel.width, sizeInPixel.height, sizeInEM.width, sizeInEM.height, pixelPerEM);
    b.indent([&]() {
        b.appendln("{}", rootView->description());
    });
    b.appendln("</Window>");

    return b.str();
}
