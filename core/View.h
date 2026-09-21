#pragma once

#include "DrawContext.h"
#include "Layout.h"
#include "Responder.h"
#include "Type.h"

#include <memory>
#include <string>
#include <vector>

class View : public Responder {
public:
    virtual ~View() = default;

    std::weak_ptr<View> parent;
    std::vector<std::shared_ptr<View>> children;

    std::shared_ptr<const Layout> layout;

    Rect frame;
    float baseline;

    virtual std::string name() const;
    virtual std::string attributes() const;
    std::string description() const;

    virtual void measure() {}
    virtual void layoutSubviews() {}
    virtual void draw(DrawContext &dc) {}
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
};

class BarlineView : public View {
public:
    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;
};

class ClefEventView : public View {
public:
    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;
};

class NoteEventView : public View {
public:
    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;
};

class NoteView : public View {
public:
    std::string name() const override;

    void measure() override;
    void layoutSubviews() override;
    void draw(DrawContext &dc) override;
};
