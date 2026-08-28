#pragma once

#include "MusicGlyph.h"

#include <QPainter>
#include <QPainterPath>
#include <unordered_map>

class ScoreRenderer {
public:
    void drawGlyph(QPainter *painter, MusicGlyph &glyph, const QBrush &brush = Qt::black);

private:
    static std::unordered_map<char32_t, QPainterPath> qPathCaches;

    QPainterPath qPathFromGlyph(MusicGlyph &glyph);
};
