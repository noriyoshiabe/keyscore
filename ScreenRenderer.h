#pragma once

#include <QPainter>
#include <QPainterPath>

#include "Renderer.h"
#include "MusicFont.h"

class ScreenRenderer : public Renderer {
public:
    void visit(BoxGeometry &box) override;
    void visit(LineGeometry &line) override;
    void visit(GlyphGeometry &glyph) override;

    QPainter &painter;
    MusicFont &font;

    ScreenRenderer(QPainter &painter, MusicFont &font) : painter(painter), font(font) {}

private:
    static std::unordered_map<char32_t, QPainterPath> qPathCaches;

    void drawGlyph(Glyph &glyph, const QBrush &brush = Qt::black);
    QPainterPath qPathFromGlyph(Glyph &glyph);
};
