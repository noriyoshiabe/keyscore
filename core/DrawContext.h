#pragma once

#include "MusicFont.h"
#include "Type.h"

#include <functional>

class DrawContext {
public:
    virtual ~DrawContext() = default;

    virtual void save() = 0;
    virtual void restore() = 0;
    virtual void scale(float x, float y) = 0;
    virtual void translate(float x, float y) = 0;

    virtual void setStrokeWidth(float width) = 0;
    virtual void setStrokeColor(Color color) = 0;
    virtual void setFillColor(Color color) = 0;

    virtual void strokeLine(float x1, float y1, float x2, float y2) = 0;
    virtual void strokeRect(Rect rect) = 0;

    virtual void fillPath(const std::function<void()> &func) = 0;
    virtual void fillGlyph(const Glyph &glyph) = 0;
    virtual void fillGlyphAt(const Glyph &glyph, float x, float y) = 0;

    virtual void moveTo(float x, float y) = 0;
    virtual void lineTo(float x, float y) = 0;
    virtual void curveTo(float cx, float cy, float x, float y) = 0;
    virtual void cubicTo(float cx1, float cy1, float cx2, float cy2, float x, float y) = 0;
};
