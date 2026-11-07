#include "SvgContext.h"

#include "core/MusicFont.h"
#include "core/Type.h"
#include "core/Util.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <functional>
#include <initializer_list>
#include <string>
#include <variant>

namespace {

// Pixels need less precision than glyph outlines, which are in staff spaces.
constexpr int PixelPrecision = 2;
constexpr int GlyphPrecision = 4;

std::string number(float value, int precision)
{
    auto text = std::format("{:.{}f}", value, precision);
    if (text.starts_with('-') && text.find_first_not_of("-0.") == std::string::npos) {
        text.erase(0, 1);
    }
    return text;
}

std::string pixel(float value)
{
    return number(value, PixelPrecision);
}

std::string coordinates(Point p, int precision)
{
    return number(p.x, precision) + " " + number(p.y, precision);
}

std::string colorAttribute(const char *name, Color color)
{
    auto channel = [](float value) { return static_cast<int>(std::lround(value * 255)); };
    auto text = std::format("{}=\"#{:02x}{:02x}{:02x}\"", name, channel(color.r), channel(color.g), channel(color.b));
    if (color.a < 1) {
        text += std::format(" {}-opacity=\"{}\"", name, number(color.a, PixelPrecision));
    }
    return text;
}

std::string glyphPathData(const Glyph &glyph)
{
    std::string data;
    auto append = [&](const char *command, std::initializer_list<Point> points) {
        data += data.empty() ? command : std::string(" ") + command;
        for (auto point : points) {
            data += " " + coordinates(point, GlyphPrecision);
        }
    };

    auto visitor = util::overloaded{
        [&](const MoveTo &c) { append("M", {c.to}); },
        [&](const LineTo &c) { append("L", {c.to}); },
        [&](const ConicTo &c) { append("Q", {c.control, c.to}); },
        [&](const CubicTo &c) { append("C", {c.control1, c.control2, c.to}); },
    };
    for (const auto &command : glyph.path) {
        std::visit(visitor, command);
    }
    return data + " Z";
}

}

void SvgContext::save()
{
    stateStack.push_back(state);
}

void SvgContext::restore()
{
    state = stateStack.back();
    stateStack.pop_back();
}

void SvgContext::scale(Point p)
{
    state.scaling = {state.scaling.x * p.x, state.scaling.y * p.y};
}

void SvgContext::translate(Point p)
{
    state.origin = toPixel(p);
}

void SvgContext::setStrokeWidth(float width)
{
    state.strokeWidth = width;
}

void SvgContext::setStrokeColor(Color color)
{
    state.strokeColor = color;
}

void SvgContext::setFillColor(Color color)
{
    state.fillColor = color;
}

void SvgContext::strokeLine(Point p1, Point p2)
{
    auto from = toPixel(p1);
    auto to = toPixel(p2);
    shapes.push_back(std::format("<line x1=\"{}\" y1=\"{}\" x2=\"{}\" y2=\"{}\" {} stroke-width=\"{}\"/>",
                                 pixel(from.x), pixel(from.y), pixel(to.x), pixel(to.y),
                                 colorAttribute("stroke", state.strokeColor), pixel(strokeWidthInPixel())));
}

void SvgContext::strokeRect(Rect rect)
{
    auto p1 = toPixel(rect.origin);
    auto p2 = toPixel({rect.maxX(), rect.maxY()});
    shapes.push_back(std::format("<rect x=\"{}\" y=\"{}\" width=\"{}\" height=\"{}\" fill=\"none\" {} stroke-width=\"{}\"/>",
                                 pixel(std::min(p1.x, p2.x)), pixel(std::min(p1.y, p2.y)), pixel(std::abs(p2.x - p1.x)), pixel(std::abs(p2.y - p1.y)),
                                 colorAttribute("stroke", state.strokeColor), pixel(strokeWidthInPixel())));
}

void SvgContext::fillPath(const std::function<void()> &func)
{
    pathData.clear();
    func();
    shapes.push_back(std::format("<path d=\"{} Z\" {}/>", pathData, colorAttribute("fill", state.fillColor)));
}

void SvgContext::fillGlyph(const Glyph &glyph)
{
    fillGlyphAt(glyph, {0, 0});
}

void SvgContext::fillGlyphAt(const Glyph &glyph, Point p)
{
    if (!glyphPaths.contains(glyph.name)) {
        glyphPaths.emplace(glyph.name, glyphPathData(glyph));
    }

    auto at = toPixel(p);
    shapes.push_back(std::format("<use href=\"#{}\" transform=\"translate({} {}) scale({} {})\" {}/>",
                                 glyph.name, pixel(at.x), pixel(at.y),
                                 number(state.scaling.x, GlyphPrecision), number(state.scaling.y, GlyphPrecision),
                                 colorAttribute("fill", state.fillColor)));
}

void SvgContext::moveTo(Point to)
{
    auto p = toPixel(to);
    pathData += std::format("{}M {} {}", pathData.empty() ? "" : " ", pixel(p.x), pixel(p.y));
}

void SvgContext::lineTo(Point to)
{
    pathData += " L " + coordinates(toPixel(to), PixelPrecision);
}

void SvgContext::curveTo(Point control, Point to)
{
    pathData += " Q " + coordinates(toPixel(control), PixelPrecision) + " " + coordinates(toPixel(to), PixelPrecision);
}

void SvgContext::cubicTo(Point control1, Point control2, Point to)
{
    pathData += " C " + coordinates(toPixel(control1), PixelPrecision) + " " + coordinates(toPixel(control2), PixelPrecision) + " " + coordinates(toPixel(to), PixelPrecision);
}

std::string SvgContext::svg() const
{
    // The fill rule and the line join match the defaults of QPainterPath and QPen,
    // and the white background matches test::render().
    auto text = std::format("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{0}\" height=\"{1}\" viewBox=\"0 0 {0} {1}\" fill-rule=\"evenodd\" stroke-linejoin=\"bevel\">\n",
                            pixel(size.width), pixel(size.height));
    text += "<defs>\n";
    for (const auto &[name, data] : glyphPaths) {
        text += std::format("<path id=\"{}\" d=\"{}\"/>\n", name, data);
    }
    text += "</defs>\n";
    text += "<rect width=\"100%\" height=\"100%\" fill=\"#ffffff\"/>\n";
    for (const auto &shape : shapes) {
        text += shape + "\n";
    }
    text += "</svg>\n";
    return text;
}

Point SvgContext::toPixel(Point p) const
{
    return {state.origin.x + state.scaling.x * p.x, state.origin.y + state.scaling.y * p.y};
}

float SvgContext::strokeWidthInPixel() const
{
    // Window::draw scales both axes by the same size, so one axis is enough.
    return state.strokeWidth * std::abs(state.scaling.x);
}
