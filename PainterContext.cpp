#include "PainterContext.h"
#include "core/Util.h"

std::unordered_map<char32_t, QPainterPath> PainterContext::qPathCaches;

void PainterContext::save() 
{
    painter->save();
}

void PainterContext::restore() 
{
    painter->restore();
}

void PainterContext::translate(float x, float y) 
{
    painter->translate(x, y);
}

void PainterContext::setStrokeWidth(float width) 
{
    painter->setPen(QPen(Qt::black, width));
}

void PainterContext::strokeLine(float x1, float y1, float x2, float y2) 
{
    painter->drawLine(QPointF(x1, y1), QPointF(x2, y2));
}

void PainterContext::fillPath(const std::function<void()> &func) 
{
    qPath = QPainterPath{};
    func();
    qPath.closeSubpath();
    painter->fillPath(qPath, brush);
}

void PainterContext::fillGlyph(const Glyph &glyph) 
{
    painter->fillPath(qPathFromGlyph(glyph), brush);
}

void PainterContext::fillGlyphAt(const Glyph &glyph, float x, float y) 
{
    painter->save();
    painter->translate(x, y);
    fillGlyph(glyph);
    painter->restore();
}

void PainterContext::moveTo(float x, float y) 
{
    qPath.moveTo(x, y);
}

void PainterContext::lineTo(float x, float y) 
{
    qPath.lineTo(x, y);
}

void PainterContext::curveTo(float cx, float cy, float x, float y) 
{
    qPath.quadTo(cx, cy, x, y);
}

void PainterContext::cubicTo(float cx1, float cy1, float cx2, float cy2, float x, float y) 
{
    qPath.cubicTo(cx1, cy1, cx2, cy2, x, y);
}

QPainterPath PainterContext::qPathFromGlyph(const Glyph &glyph)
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
