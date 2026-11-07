#include "PainterContext.h"

#include "core/MusicFont.h"
#include "core/Type.h"
#include "core/Util.h"

#include <functional>
#include <unordered_map>
#include <variant>

std::unordered_map<GlyphID, QPainterPath> PainterContext::qPathCaches;

namespace {

QColor qColor(Color color)
{
    return QColor::fromRgbF(color.r, color.g, color.b, color.a);
}

}

QPen PainterContext::State::pen() const
{
    return QPen(qColor(strokeColor), strokeWidth, Qt::SolidLine, Qt::FlatCap);
}

QBrush PainterContext::State::brush() const
{
    return QBrush(qColor(fillColor));
}

void PainterContext::save()
{
    painter->save();

    stateStack.push_back(state);
}

void PainterContext::restore()
{
    painter->restore();

    state = stateStack.back();
    stateStack.pop_back();
}

void PainterContext::scale(Point p)
{
    painter->scale(p.x, p.y);
}

void PainterContext::translate(Point p)
{
    painter->translate(p.x, p.y);
}

void PainterContext::setStrokeWidth(float width)
{
    state.strokeWidth = width;
}

void PainterContext::setStrokeColor(Color color)
{
    state.strokeColor = color;
}

void PainterContext::setFillColor(Color color)
{
    state.fillColor = color;
}

void PainterContext::strokeLine(Point p1, Point p2)
{
    painter->setPen(state.pen());
    painter->drawLine(QPointF(p1.x, p1.y), QPointF(p2.x, p2.y));
}

void PainterContext::strokeRect(Rect rect)
{
    painter->setPen(state.pen());
    painter->drawRect(QRectF(rect.origin.x, rect.origin.y, rect.size.width, rect.size.height));
}

void PainterContext::fillPath(const std::function<void()> &func)
{
    qPath = QPainterPath{};
    func();
    qPath.closeSubpath();
    painter->fillPath(qPath, state.brush());
}

void PainterContext::fillGlyph(const Glyph &glyph)
{
    painter->fillPath(qPathFromGlyph(glyph), state.brush());
}

void PainterContext::fillGlyphAt(const Glyph &glyph, Point p)
{
    painter->save();
    painter->translate(p.x, p.y);
    fillGlyph(glyph);
    painter->restore();
}

void PainterContext::moveTo(Point to)
{
    qPath.moveTo(to.x, to.y);
}

void PainterContext::lineTo(Point to)
{
    qPath.lineTo(to.x, to.y);
}

void PainterContext::curveTo(Point control, Point to)
{
    qPath.quadTo(control.x, control.y, to.x, to.y);
}

void PainterContext::cubicTo(Point control1, Point control2, Point to)
{
    qPath.cubicTo(control1.x, control1.y, control2.x, control2.y, to.x, to.y);
}

QPainterPath PainterContext::qPathFromGlyph(const Glyph &glyph)
{
    if (auto it = qPathCaches.find(glyph.id); it != qPathCaches.end()) {
        return it->second;
    }

    QPainterPath qPath;

    auto pathCommandVisitor = util::overloaded{
        [&](const MoveTo &c) { qPath.moveTo(c.to.x, c.to.y); },
        [&](const LineTo &c) { qPath.lineTo(c.to.x, c.to.y); },
        [&](const ConicTo &c) { qPath.quadTo(c.control.x, c.control.y, c.to.x, c.to.y); },
        [&](const CubicTo &c) { qPath.cubicTo(c.control1.x, c.control1.y, c.control2.x, c.control2.y, c.to.x, c.to.y); },
    };

    for (const auto &cmd : glyph.path) {
        std::visit(pathCommandVisitor, cmd);
    }

    qPath.closeSubpath();
    qPathCaches[glyph.id] = qPath;

    return qPath;
}
