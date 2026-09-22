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

void Window::setWindowSize(Size sizeInPixel, float pixelPerEM)
{
    this->sizeInPixel = sizeInPixel;
    this->pixelPerEM = pixelPerEM;

    sizeInEM = sizeInPixel / pixelPerEM;
}

void Window::layout()
{
    visitMeasure(*rootView);
    visitLayout(*rootView);
}

void Window::draw(DrawContext &dc)
{
    dc.translate({ 0, sizeInPixel.height });
    dc.scale({ pixelPerEM, -pixelPerEM });
    visitDraw(*rootView, dc);
}

void Window::dispatchMouseDown(MouseButtonKind kind, Point point)
{
    point -= Point(0, sizeInPixel.height);
    point /= Point(pixelPerEM, -pixelPerEM);

    auto event = Event(EventCode::MouseDown, { kind, point });

    if (auto view = rootView->hitTest(event.mouseButton.point, event)) {
        if (!view->handleEvent(event)) {
            pointingViews[event.mouseButton.kind] = view;
        }
    }
}

void Window::dispatchMouseUp(MouseButtonKind kind, Point point)
{
    point -= Point(0, sizeInPixel.height);
    point /= Point(pixelPerEM, -pixelPerEM);

    auto event = Event(EventCode::MouseUp, { kind, point });

    auto it = pointingViews.find(event.mouseButton.kind);
    if (it != pointingViews.end()) {
        auto view = it->second;

        if (!view->handleEvent(event)) {
            auto parent = view->parent.lock();
            auto point = parent ? event.pointInView(*parent) : event.mouseButton.point;

            if (view->frame.contains(point)) {
                auto click = ActionClick(event.mouseButton.kind, point);
                Action::send(*view, click);
            }
        }

        pointingViews.erase(it);
    }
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
# if 1
    dc.save();
    dc.setStrokeWidth(0.1);
    dc.setStrokeColor(Color::red());
    dc.strokeRect(view.frame);
    dc.restore();
#endif

    dc.save();
    dc.translate(view.frame.origin + view.offset);

    view.draw(dc);

    for (auto child : view.children) {
        visitDraw(*child, dc);
    }

    dc.restore();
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
