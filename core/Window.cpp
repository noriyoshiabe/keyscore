#include "Window.h"

#include "DrawContext.h"
#include "Type.h"
#include "Util.h"
#include "View.h"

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
    dc.scale({ pixelPerEM, -pixelPerEM });
    visitDraw(*rootView, dc);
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
    dc.translate({ view.frame.origin.x, view.frame.origin.y + view.baseline });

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
