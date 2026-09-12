#include <QPainter>
#include <QPainterPath>

#include "core/DrawContext.h"

class PainterContext : public DrawContext {
public:
    QPainter *painter;

    void save() override;
    void restore() override;
    void translate(float x, float y) override;

    void setStrokeWidth(float width) override;

    void strokeLine(float x1, float y1, float x2, float y2) override;

    void fillPath(const std::function<void()> &func) override;
    void fillGlyph(const Glyph &glyph) override;
    void fillGlyphAt(const Glyph &glyph, float x, float y) override;

    void moveTo(float x, float y) override;
    void lineTo(float x, float y) override;
    void curveTo(float cx, float cy, float x, float y) override;
    void cubicTo(float cx1, float cy1, float cx2, float cy2, float x, float y) override;

private:
    QPainterPath qPath;
    QBrush brush = Qt::black;

    static std::unordered_map<char32_t, QPainterPath> qPathCaches;
    QPainterPath qPathFromGlyph(const Glyph &glyph);
};
