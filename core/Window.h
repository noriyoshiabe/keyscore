#pragma once

#include "DrawContext.h"
#include "Event.h"
#include "LayoutInflater.h"
#include "Responder.h"
#include "Type.h"
#include "View.h"
#include "ViewInflater.h"

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>

class Controller;

class Window : public Responder {
public:
    std::weak_ptr<Controller> controller;
    std::shared_ptr<View> rootView;

    std::unique_ptr<LayoutInflater> layoutInflater;
    std::unique_ptr<ViewInflater> viewInflater;

    PageFormat pageFormat = PageFormat::a4();
    // Whether the pages are shown as paper, on a gray ground with a gap around them.
    // The tests draw the pages alone, as they would be printed.
    bool showsPaper = true;

    Size sizeInPixel;
    float pixelPerEM = 10;

    // The pages fill the width of the window, so a resize changes the scale and not the line breaks.
    void setWindowSize(Size sizeInPixel);

    // How far the window is scrolled down, from the top of the first page, in staff spaces.
    float scrollTop() const;
    // Scrolls as close to `top` as the pages allow.
    void scrollTo(float top);
    // The height of all pages with the gaps around them, and the height that the window shows, in staff spaces.
    float contentHeight() const;
    float viewportHeight() const;

    // Where the cursor is drawn, in the coordinates of the layout.
    std::optional<Rect> cursorRect() const;
    // Scrolls as little as it takes to show the system of the cursor.
    void revealCursor();
    // The measure of the system nearest to `point` that is nearest to it across, in the coordinates of the layout.
    std::optional<int> measureNear(Point point) const;

    void layout();
    void draw(DrawContext &dc);

    void dispatchMouseDown(const MouseEvent &event);
    void dispatchMouseUp(const MouseEvent &event);
    void dispatchKeyEvent(const KeyEvent &event);

    std::shared_ptr<Responder> nextResponder() override;

    std::string description() const;

private:
    std::unordered_map<MouseButton, std::shared_ptr<View>> pointingViews;
    float top = 0;

    float paperGap() const;
    // Where the top left corner of the window is in the coordinates of the layout.
    Point viewportOrigin() const;
    Rect visibleRect() const;

    void visitMeasure(View &view);
    void visitLayout(View &view);
    void visitDraw(View &view, DrawContext &dc);

    const MouseEvent transformMouseEvent(const MouseEvent &event);
};
