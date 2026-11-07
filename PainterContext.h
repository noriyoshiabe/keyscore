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
        float strokeWidth = 1;
        Color strokeColor = Color::black();
        Color fillColor = Color::black();

        QPen pen() const;
        QBrush brush() const;
    };

    PainterContext(QPainter *painter)
        : painter(painter) {}

    QPainter *painter;

    void save() override;
    void restore() override;
    void scale(Point p) override;
    void translate(Point p) override;

    void setStrokeWidth(float width) override;
    void setStrokeColor(Color color) override;
    void setFillColor(Color color) override;

    void strokeLine(Point p1, Point p2) override;
    void strokeRect(Rect rect) override;

    void fillPath(const std::function<void()> &func) override;
    void fillGlyph(const Glyph &glyph) override;
    void fillGlyphAt(const Glyph &glyph, Point p) override;

    void moveTo(Point to) override;
    void lineTo(Point to) override;
    void curveTo(Point cp, Point to) override;
    void cubicTo(Point cp1, Point cp2, Point to) override;

private:
    QPainterPath qPath;

    State state;

    std::vector<State> stateStack;

    static std::unordered_map<GlyphID, QPainterPath> qPathCaches;
    QPainterPath qPathFromGlyph(const Glyph &glyph);
};
