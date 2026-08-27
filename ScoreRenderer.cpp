#include "ScoreRenderer.h"

std::unordered_map<char16_t, QPainterPath> ScoreRenderer::glyphPaths;

void ScoreRenderer::initialize(std::vector<MusicGlyph> glyphs)
{
    for (auto glyph : glyphs) {
        QPainterPath path;

        for (auto &cmd : glyph.commands) {
            switch (cmd.type) {
            case MusicGlyphDrawType::Move:
                {
                    const auto& p = cmd.points[0];
                    path.moveTo(p.x, p.y);
                }
                break;
            case MusicGlyphDrawType::Line:
                {
                    const auto& p = cmd.points[0];
                    path.lineTo(p.x, p.y);
                }
                break;
            case MusicGlyphDrawType::Conic:
                {
                    const auto& cp = cmd.points[0];
                    const auto& tp = cmd.points[1];
                    path.quadTo(cp.x, cp.y, tp.x, tp.y);
                }
                break;
            case MusicGlyphDrawType::Cubic:
                {
                    const auto& cp1 = cmd.points[0];
                    const auto& cp2 = cmd.points[1];
                    const auto& tp  = cmd.points[2];
                    path.cubicTo(cp1.x, cp1.y, cp2.x, cp2.y, tp.x, tp.y);
                }
                break;
            }
        }

        path.closeSubpath();

        glyphPaths[glyph.charCode] = path;
    }
}

void ScoreRenderer::drawGlyph(QPainter *painter, char16_t charCode, const QBrush &brush)
{
    if (auto it = glyphPaths.find(charCode); it != glyphPaths.end()) {
        painter->fillPath(it->second, brush);
    }
}
