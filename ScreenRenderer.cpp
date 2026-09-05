#include "ScreenRenderer.h"
#include "Geometry.h"
#include "Util.h"

std::unordered_map<char32_t, QPainterPath> ScreenRenderer::qPathCaches;

void ScreenRenderer::visit(RootGeometry &root)
{
    for (auto &child : root.children) {
        child->accept(*this);
    }
}

void ScreenRenderer::visit(StaffGeometry &staff)
{
    // TODO

    painter.translate(50.0, 100.0);
    painter.scale(10, -10);

    painter.setPen(QPen(Qt::black, font.engravingDefaults.staffLineThickness));

    painter.drawLine(QPointF(0, -1.0f), QPointF(50, -1.0f));
    painter.drawLine(QPointF(0,  0.0f), QPointF(50,  0.0f));
    painter.drawLine(QPointF(0,  1.0f), QPointF(50,  1.0f));
    painter.drawLine(QPointF(0,  2.0f), QPointF(50,  2.0f));
    painter.drawLine(QPointF(0,  3.0f), QPointF(50,  3.0f));

    float currentX = 0;
    Glyph g;

    currentX += 0.5;

    painter.save();
    painter.translate(currentX, -2 * 0.5 + 1);

    g = font.glyphs[GlyphID::gClef];
    drawGlyph(g);

    painter.restore();

    currentX += g.advanceWidth;
    currentX += 0.5;

    painter.save();
    painter.translate(currentX, 0);

    g = font.glyphs[GlyphID::timeSig4];
    drawGlyph(g);

    painter.translate(0, 2);

    g = font.glyphs[GlyphID::timeSig4];
    drawGlyph(g);

    painter.restore();

    currentX += g.advanceWidth;
    currentX += 1.2;

    painter.save();
    painter.translate(currentX, -2);

    g = font.glyphs[GlyphID::noteheadWhole];
    drawGlyph(g);

    float ledgerLineLeft = g.bBox.SW.x - font.engravingDefaults.legerLineExtension;
    float ledgerLineRight = g.bBox.NE.x + font.engravingDefaults.legerLineExtension;

    painter.setPen(QPen(Qt::black, font.engravingDefaults.legerLineThickness));
    painter.drawLine(QPointF(ledgerLineLeft, 0), QPointF(ledgerLineRight, 0));

    painter.restore();

    currentX += g.advanceWidth;
    currentX += std::pow(4, 0.6) * 2;

    painter.save();
    painter.translate(currentX, 0);

    painter.setPen(QPen(Qt::black, font.engravingDefaults.thinBarlineThickness));
    painter.drawLine(QPointF(0, -1), QPointF(0, 3));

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
