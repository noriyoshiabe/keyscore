#include "ScreenRenderer.h"
#include "Geometry.h"
#include "Util.h"

std::unordered_map<char32_t, QPainterPath> ScreenRenderer::qPathCaches;

void ScreenRenderer::visit(BoxGeometry &box)
{
    painter.save();
    painter.translate(box.origin.x, box.origin.y);

    for (auto &child : box.children) {
        child->accept(*this);
    }

    painter.restore();
}

void ScreenRenderer::visit(LineGeometry &line)
{
    painter.setPen(QPen(Qt::black, line.thickness));
    painter.drawLine(QPointF(line.start.x, line.start.y), QPointF(line.end.x, line.end.y));
}

void ScreenRenderer::visit(GlyphGeometry &glyph)
{
    painter.save();
    painter.translate(glyph.origin.x, glyph.origin.y);
    drawGlyph(font.glyphs[glyph.glyphID]);
    painter.restore();
}

void ScreenRenderer::drawGlyph(Glyph &glyph, const QBrush &brush)
{
    painter.fillPath(qPathFromGlyph(glyph), brush);
}

QPainterPath ScreenRenderer::qPathFromGlyph(Glyph &glyph)
{
    if (auto it = qPathCaches.find(glyph.codepoint); it != qPathCaches.end()) {
        return it->second;
    }

    QPainterPath qPath;

    for (const auto& cmd : glyph.path) {
        std::visit(util::overloaded {
            [&](const MoveTo &c) {
                qPath.moveTo(c.to.x, c.to.y);
            },
            [&](const LineTo &c) {
                qPath.lineTo(c.to.x, c.to.y);
            },
            [&](const ConicTo &c) {
                qPath.quadTo(c.control.x, c.control.y, c.to.x, c.to.y);
            },
            [&](const CubicTo &c) {
                qPath.cubicTo(c.control1.x, c.control1.y, c.control2.x, c.control2.y, c.to.x, c.to.y);
            },
        }, cmd);
    }

    qPath.closeSubpath();
    qPathCaches[glyph.codepoint] = qPath;

    return qPath;
}
