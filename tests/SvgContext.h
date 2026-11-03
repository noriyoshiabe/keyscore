#pragma once

#include "core/DrawContext.h"
#include "core/MusicFont.h"
#include "core/Type.h"

#include <functional>
#include <map>
#include <string>
#include <vector>

// Records a drawing as text for the snapshot tests.
//
// It writes the final shapes in absolute pixels, one per line, and not the calls that made them.
// So a refactoring that nests save() and translate() differently keeps the snapshot,
// and only a change of the output changes it. The drawing order is kept, because it decides what overlaps what.
class SvgContext : public DrawContext {
public:
    explicit SvgContext(Size size)
        : size(size) {}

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
    void curveTo(Point control, Point to) override;
    void cubicTo(Point control1, Point control2, Point to) override;

    std::string svg() const;

private:
    struct State {
        Point origin;
        Point scaling = {1, 1};
        // FIXME: PainterContext starts with a pen of width 0.1, although its state says 1.
        // This follows the pen, which is what appears on screen. See the bug list in docs/roadmap.md.
        float strokeWidth = 0.1;
        Color strokeColor = Color::black();
        Color fillColor = Color::black();
    };

    Size size;
    State state;
    std::vector<State> stateStack;

    std::map<std::string, std::string, std::less<>> glyphPaths;
    std::vector<std::string> shapes;
    std::string pathData;

    Point toPixel(Point p) const;
    float strokeWidthInPixel() const;
};
