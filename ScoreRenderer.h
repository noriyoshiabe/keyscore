#pragma once

#include "MusicGlyph.h"

#include <QPainter>
#include <QPainterPath>
#include <unordered_map>

class ScoreRenderer {
public:
    static void initialize(std::vector<MusicGlyph> glyphs);

    void drawGlyph(QPainter *painter, char16_t charCode, const QBrush &brush = Qt::black);

private:
    static std::unordered_map<char16_t, QPainterPath> glyphPaths;
};
