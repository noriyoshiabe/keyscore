#include "core/DrawContext.h"
#include "core/MusicFont.h"
#include "core/Type.h"

#include <QPainter>
#include <QPainterPath>

#include <functional>
#include <unordered_map>
#include <vector>

class PainterContext : public DrawContext {
public:
    struct State {
        float strokeWidth;
        Color strokeColor;
        Color fillColor;

        QPen pen;
        QBrush brush;
    };

    PainterContext(QPainter *painter) : painter(painter) {}

    QPainter *painter;

    void save() override;
    void restore() override;
    void scale(float x, float y) override;
    void translate(float x, float y) override;

    void setStrokeWidth(float width) override;
    void setStrokeColor(Color color) override;
    void setFillColor(Color color) override;

    void strokeLine(float x1, float y1, float x2, float y2) override;
    void strokeRect(Rect rect) override;

    void fillPath(const std::function<void()> &func) override;
    void fillGlyph(const Glyph &glyph) override;
    void fillGlyphAt(const Glyph &glyph, float x, float y) override;

    void moveTo(float x, float y) override;
    void lineTo(float x, float y) override;
    void curveTo(float cx, float cy, float x, float y) override;
    void cubicTo(float cx1, float cy1, float cx2, float cy2, float x, float y) override;

private:
    QPainterPath qPath;

    State state = {
        .strokeWidth = 1,
        .strokeColor = Color::black(),
        .fillColor = Color::black(),
        .pen = QPen(Qt::black, 0.1),
        .brush = Qt::black,
    };

    std::vector<State> stateStack;

    static std::unordered_map<GlyphID, QPainterPath> qPathCaches;
    QPainterPath qPathFromGlyph(const Glyph &glyph);
};
