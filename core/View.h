#pragma once

#include "Document.h"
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

    virtual void measure() {}
    virtual void layoutSubviews() {}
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

private:
    std::optional<float> cursorX() const;
};

class TimeSignatureView : public View {
public:
    std::shared_ptr<const TimeSignature> target;

    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;

    bool isSelected() override;
};

class BarlineView : public View {
public:
    std::shared_ptr<const Barline> target;

    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;

    bool isSelected() override;
};

class ClefEventView : public View {
public:
    std::shared_ptr<const ClefEvent> target;

    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;

    bool isSelected() override;
};

class NoteEventView : public View {
public:
    std::shared_ptr<const NoteEvent> target;

    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;

    bool isSelected() override;
};

class NoteView : public View {
public:
    std::shared_ptr<const Note> target;

    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;

    bool isSelected() override;
};
