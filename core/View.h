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

    Rect frame;
    float baseline;

    virtual std::string name() const;
    virtual std::string attributes() const;
    std::string description() const;

    virtual void measure() {}
    virtual void layout() {}
    virtual void draw(DrawContext &dc) {}
};

class MeasureView : public View {
public:
    std::shared_ptr<const MeasureLayout> layoutRef;

    std::string name() const override;

    void measure() override;
    void layout() override;
    void draw(DrawContext &dc) override;
};

class StaffView : public View {
public:
    std::shared_ptr<const StaffLayout> layoutRef;

    std::string name() const override;

    void measure() override;
    void layout() override;
    void draw(DrawContext &dc) override;
};

class TimeSignatureView : public View {
public:
    std::shared_ptr<const TimeSignatureLayout> layoutRef;

    std::string name() const override;

    void measure() override;
    void layout() override;
    void draw(DrawContext &dc) override;
};

class BarlineView : public View {
public:
    std::shared_ptr<const BarlineLayout> layoutRef;

    std::string name() const override;

    void measure() override;
    void layout() override;
    void draw(DrawContext &dc) override;
};

class ClefEventView : public View {
public:
    std::shared_ptr<const ClefEventLayout> layoutRef;

    std::string name() const override;

    void measure() override;
    void layout() override;
    void draw(DrawContext &dc) override;
};

class NoteEventView : public View {
public:
    std::shared_ptr<const NoteEventLayout> layoutRef;

    std::string name() const override;

    void measure() override;
    void layout() override;
    void draw(DrawContext &dc) override;
};

class NoteView : public View {
public:
    std::shared_ptr<const NoteLayout> layoutRef;

    std::string name() const override;

    void measure() override;
    void layout() override;
    void draw(DrawContext &dc) override;
};
