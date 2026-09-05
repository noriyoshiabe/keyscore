#include "ScreenRenderer.h"
#include "Geometry.h"
#include "Util.h"

std::unordered_map<char32_t, QPainterPath> ScreenRenderer::qPathCaches;

void ScreenRenderer::visit(RootGeometry &root)
{
    painter.translate(50.0, 100.0);
    painter.scale(10, -10);

    for (auto &child : root.children) {
        child->accept(*this);
    }
}

void ScreenRenderer::visit(StaffGeometry &staff)
{
    for (auto element : staff.elements) {
        std::visit(util::overloaded {
            [&](const LineElement &e) {
                painter.setPen(QPen(Qt::black, e.thickness));
                painter.drawLine(QPointF(e.start.x, e.start.y), QPointF(e.end.x, e.end.y));
            },
            [&](const GlyphElement &e) {
                painter.save();
                painter.translate(e.point.x, e.point.y);
                drawGlyph(font.glyphs[e.glyphID]);
                painter.restore();
            },
        }, element);
    }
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
