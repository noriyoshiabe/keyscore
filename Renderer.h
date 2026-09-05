#pragma once

#include <QPainter>
#include <QPainterPath>

#include "MusicFont.h"
#include "Geometry.h"

class Renderer {
public:
    QPainter &painter;
    MusicFont &font;

    Renderer(QPainter &painter, MusicFont &font) : painter(painter), font(font) {}
    void render(const Geometry &geometry);

    void operator()(const LineGeometry &line);
    void operator()(const GlyphGeometry &glyph);
    void operator()(const BoxGeometry &box);

private:
    static std::unordered_map<char32_t, QPainterPath> qPathCaches;

    void drawGlyph(Glyph &glyph, const QBrush &brush = Qt::black);
    QPainterPath qPathFromGlyph(Glyph &glyph);
};
