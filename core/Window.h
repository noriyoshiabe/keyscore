#pragma once

#include "Responder.h"
#include "View.h"
#include "DrawContext.h"

class Controller;

class Window : public Responder {
public:
    std::shared_ptr<View> rootView;

    Size sizeInPixel;
    Size sizeInEM;
    float pixelPerEM;

    void setWindowSize(Size sizeInPixel, float pixelPerEM);
    void layout();
    void draw(DrawContext &dc);

    std::string description() const;

private:
    void visitMeasure(View &view);
    void visitLayout(View &view);
    void visitDraw(View &view, DrawContext &dc);
};

