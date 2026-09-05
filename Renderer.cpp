#include "Renderer.h"
#include "Util.h"
#include <variant>

std::unordered_map<char32_t, QPainterPath> Renderer::qPathCaches;

void Renderer::render(const Geometry &geometry)
{
    std::visit(*this, geometry);
}

void Renderer::operator()(const BoxGeometry &box)
{
    painter.save();
    painter.translate(box.origin.x, box.origin.y);

    for (auto &child : box.children) {
        std::visit(*this, child);
    }

    painter.restore();
}

void Renderer::operator()(const LineGeometry &line)
{
    painter.setPen(QPen(Qt::black, line.thickness));
    painter.drawLine(QPointF(line.start.x, line.start.y), QPointF(line.end.x, line.end.y));
}

void Renderer::operator()(const GlyphGeometry &glyph)
{
    painter.save();
    painter.translate(glyph.origin.x, glyph.origin.y);
    drawGlyph(font.glyphs[glyph.glyphID]);
    painter.restore();
}

void Renderer::drawGlyph(Glyph &glyph, const QBrush &brush)
{
    painter.fillPath(qPathFromGlyph(glyph), brush);
}

QPainterPath Renderer::qPathFromGlyph(Glyph &glyph)
{
    if (auto it = qPathCaches.find(glyph.codepoint); it != qPathCaches.end()) {
        return it->second;
    }

    QPainterPath qPath;

    auto pathCommandVisitor = util::overloaded {
        [&](const MoveTo &c) { qPath.moveTo(c.to.x, c.to.y); },
        [&](const LineTo &c) { qPath.lineTo(c.to.x, c.to.y); },
        [&](const ConicTo &c) { qPath.quadTo(c.control.x, c.control.y, c.to.x, c.to.y); },
        [&](const CubicTo &c) { qPath.cubicTo(c.control1.x, c.control1.y, c.control2.x, c.control2.y, c.to.x, c.to.y); },
    };

    for (const auto& cmd : glyph.path) {
        std::visit(pathCommandVisitor, cmd);
    }

    qPath.closeSubpath();
    qPathCaches[glyph.codepoint] = qPath;

    return qPath;
}
