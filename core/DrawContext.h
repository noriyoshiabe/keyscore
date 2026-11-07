#pragma once

#include "MusicFont.h"
#include "Type.h"

#include <functional>

// A new context strokes and fills in black, and strokes lines 1 unit wide.
class DrawContext {
public:
    virtual ~DrawContext() = default;

    virtual void save() = 0;
    virtual void restore() = 0;
    virtual void scale(Point p) = 0;
    virtual void translate(Point p) = 0;

    virtual void setStrokeWidth(float width) = 0;
    virtual void setStrokeColor(Color color) = 0;
    virtual void setFillColor(Color color) = 0;

    virtual void strokeLine(Point p1, Point p2) = 0;
    virtual void strokeRect(Rect rect) = 0;

    virtual void fillPath(const std::function<void()> &func) = 0;
    virtual void fillGlyph(const Glyph &glyph) = 0;
    virtual void fillGlyphAt(const Glyph &glyph, Point p) = 0;

    virtual void moveTo(Point to) = 0;
    virtual void lineTo(Point to) = 0;
    virtual void curveTo(Point control, Point to) = 0;
    virtual void cubicTo(Point control1, Point control2, Point to) = 0;
};
