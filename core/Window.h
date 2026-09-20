#pragma once

#include "DrawContext.h"
#include "Responder.h"
#include "Type.h"
#include "View.h"

#include <memory>
#include <string>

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

