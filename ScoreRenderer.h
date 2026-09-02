#pragma once

#include "Glyph.h"
#include "Document.h"

#include <QPainter>
#include <QPainterPath>
#include <unordered_map>

class ScoreRenderer {
public:
    ScoreRenderer();

    void render(QPainter *painter);

private:
    static std::unordered_map<char32_t, QPainterPath> qPathCaches;
    Document document;

    void drawGlyph(QPainter *painter, Glyph &glyph, const QBrush &brush = Qt::black);
    QPainterPath qPathFromGlyph(Glyph &glyph);
};
