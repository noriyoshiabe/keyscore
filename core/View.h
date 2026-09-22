#pragma once

#include "DrawContext.h"
#include "Event.h"
#include "Layout.h"
#include "Responder.h"
#include "Type.h"
#include "ViewContext.h"

#include <memory>
#include <string>
#include <vector>

class Window;

class View : public Responder, public std::enable_shared_from_this<View> {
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

    virtual void measure() {}
    virtual void layoutSubviews() {}
    virtual void draw(DrawContext &dc);

    void setWindow(std::shared_ptr<Window> window);
    std::shared_ptr<Responder> nextResponder() override;

    std::shared_ptr<View> hitTest(Point point, const Event &event);
    Point convertPointFrom(Point point, View &view);

    virtual bool handleEvent(const Event &event) { return false; };

    virtual ID targetID() { return ID::zero(); }
    bool isSelected();
};

class RootView : public View {
public:
    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;
};

class MeasureView : public View {
public:
    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;
};

class StaffView : public View {
public:
    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;
};

class TimeSignatureView : public View {
public:
    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;

    ID targetID() override;
};

class BarlineView : public View {
public:
    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;

    ID targetID() override;
};

class ClefEventView : public View {
public:
    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;

    ID targetID() override;
};

class NoteEventView : public View {
public:
    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;

    ID targetID() override;
};

class NoteView : public View {
public:
    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;

    ID targetID() override;
};
