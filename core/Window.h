#pragma once

#include "DrawContext.h"
#include "Event.h"
#include "LayoutInflater.h"
#include "Responder.h"
#include "Type.h"
#include "View.h"
#include "ViewInflater.h"

#include <memory>
#include <string>
#include <unordered_map>

class Controller;

class Window : public Responder {
public:
    std::weak_ptr<Controller> controller;
    std::shared_ptr<View> rootView;

    std::unique_ptr<LayoutInflater> layoutInflater;
    std::unique_ptr<ViewInflater> viewInflater;

    Size sizeInPixel;
    Size sizeInEM;
    float pixelPerEM = 10;

    void setWindowSize(Size sizeInPixel);

    void layout();
    void draw(DrawContext &dc);

    void dispatchMouseDown(const MouseEvent &event);
    void dispatchMouseUp(const MouseEvent &event);
    void dispatchKeyEvent(const KeyEvent &event);

    std::shared_ptr<Responder> nextResponder() override;

    std::string description() const;

private:
    std::unordered_map<MouseButton, std::shared_ptr<View>> pointingViews;

    void visitMeasure(View &view);
    void visitLayout(View &view);
    void visitDraw(View &view, DrawContext &dc);

    const MouseEvent transformMouseEvent(const MouseEvent &event);
};
