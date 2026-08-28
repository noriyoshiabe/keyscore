#include "ScoreRenderer.h"
#include "MusicGlyph.h"
#include "Util.h"

std::unordered_map<char32_t, QPainterPath> ScoreRenderer::qPathCaches;

void ScoreRenderer::drawGlyph(QPainter *painter, MusicGlyph &glyph, const QBrush &brush)
{
    painter->fillPath(qPathFromGlyph(glyph), brush);
}

QPainterPath ScoreRenderer::qPathFromGlyph(MusicGlyph &glyph)
{
    if (auto it = qPathCaches.find(glyph.codepoint); it != qPathCaches.end()) {
        return it->second;
    }

    QPainterPath qPath;

    for (const auto& cmd : glyph.path) {
        std::visit(util::overloaded {
            [&qPath](const MoveTo& c) {
                qPath.moveTo(c.to.x, c.to.y);
            },
            [&qPath](const LineTo& c) {
                qPath.lineTo(c.to.x, c.to.y);
            },
            [&qPath](const ConicTo& c) {
                qPath.quadTo(c.control.x, c.control.y, c.to.x, c.to.y);
            },
            [&qPath](const CubicTo& c) {
                qPath.cubicTo(c.control1.x, c.control1.y, c.control2.x, c.control2.y, c.to.x, c.to.y);
            },
        }, cmd);
    }

    qPath.closeSubpath();
    qPathCaches[glyph.codepoint] = qPath;

    return qPath;
}
