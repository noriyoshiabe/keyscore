#pragma once

#include "DrawContext.h"
#include "Event.h"
#include "Layout.h"
#include "Responder.h"
#include "Type.h"
#include "ViewContext.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

class Window;

class View : public Responder {
public:
    virtual ~View() = default;

    std::weak_ptr<Window> window;
    std::weak_ptr<View> parent;
    std::vector<std::shared_ptr<View>> children;

    std::shared_ptr<ViewContext> ctx;
    std::shared_ptr<const Layout> layout;

    Rect frame;
    Point offset;

    virtual std::string name() const;
    virtual std::string attributes() const;
    std::string description() const;

    // By default a view shows a container layout: the frame is the bBox of the layout, and the origin is its position.
    virtual void measure();
    virtual void layoutSubviews();
    virtual void draw(DrawContext &dc);

    void setWindow(std::shared_ptr<Window> window);
    std::shared_ptr<Responder> nextResponder() override;

    std::shared_ptr<View> hitTest(Point point);
    Point convertPointFrom(Point point, View &view);
    bool handleEvent(const Event &event) override;

    virtual bool isSelected();
};

class RootView : public View {
public:
    std::string name() const override;

    void measure() override;
};

class PageView : public View {
public:
    std::string name() const override;

    // Draws the sheet of paper under the page, when the window shows the pages as paper.
    void draw(DrawContext &dc) override;
};

class SystemView : public View {
public:
    std::string name() const override;

    void draw(DrawContext &dc) override;
};

class MeasureView : public View {
public:
    std::string name() const override;
};

class StaffView : public View {
public:
    std::string name() const override;

    // The cursor is drawn from below the bottom line to the top line.
    static constexpr float CursorBottom = -2;
    static constexpr float CursorTop = 4;

    // The x of the cursor in the coordinates of the staff, or none when the cursor is not in it.
    std::optional<float> cursorX() const;

    void draw(DrawContext &dc) override;
};

// Shows any ElementLayout.
class ElementView : public View {
public:
    std::string name() const override;

    void measure() override;

    ID modelID() const;
    bool isSelected() override;
};
