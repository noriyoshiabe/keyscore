#include "Layout.h"

#include "Beam.h"
#include "Document.h"
#include "DrawContext.h"
#include "LayoutContext.h"
#include "MusicFont.h"
#include "Path.h"
#include "TextFont.h"
#include "Type.h"
#include "Util.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <format>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

constexpr float DefaultMargin = 0.5;
constexpr float DotGap = 0.25;

namespace {

float dotsWidth(const LayoutContext &ctx, int dots)
{
    return dots * (DotGap + ctx.font->glyphs.at(GlyphID::augmentationDot).bBox.width());
}

const StaffLayout &staffOf(const Layout &element)
{
    return element.parent.lock()->as<StaffLayout>();
}

// Clefs stand with their middles in a line, so that clefs of different widths on the staves of a system look aligned.
// Their origins are in their middles, which the column aligns.
// See docs/decisions/0054-serif-tab-clefs-centered.md.
float clefMiddle(const Glyph &glyph)
{
    return (glyph.bBox.SW.x + glyph.bBox.NE.x) / 2;
}

// The space after a note or a rest that never shrinks, so that short notes and their flags stay apart.
constexpr float MinNoteGap = 0.5;

Margin marginOfVoiceEvent(Fraction time)
{
    return {time == Fraction::zero() ? DefaultMargin * 2 : 0, MinNoteGap};
}

// Draws the dots from `left` to the right, centered on y.
void drawDots(DrawContext &dc, const LayoutContext &ctx, float left, float y, int dots)
{
    auto &glyph = ctx.font->glyphs.at(GlyphID::augmentationDot);
    for (int i = 0; i < dots; ++i) {
        dc.fillGlyphAt(glyph, {left + DotGap + i * (DotGap + glyph.bBox.width()), y});
    }
}

// An ellipse around `center`, as four cubic Bézier curves, one for each quarter.
// A quarter of a unit circle from (1, 0) to (0, 1) is closest with the control points (1, k) and (k, 1),
// where k = 4/3 * (sqrt(2) - 1), which puts the middle of the curve on the circle.
// The ellipse scales the unit circle by `radiusX` and `radiusY`.
// `clockwise` reverses the direction, so that an ellipse inside another one cuts a hole with either fill rule.
void addEllipse(DrawContext &dc, Point center, float radiusX, float radiusY, bool clockwise)
{
    constexpr float K = 0.5522847498f;
    float s = clockwise ? -1 : 1;
    auto at = [&](float x, float y) { return Point(center.x + x * radiusX, center.y + s * y * radiusY); };
    dc.moveTo(at(1, 0));
    dc.cubicTo(at(1, K), at(K, 1), at(0, 1));
    dc.cubicTo(at(-K, 1), at(-1, K), at(-1, 0));
    dc.cubicTo(at(-1, -K), at(-K, -1), at(0, -1));
    dc.cubicTo(at(K, -1), at(1, -K), at(1, 0));
}

// A tie or a slur bows down, or up when it is above, by `depth` between its ends.
// It is the area between two cubic Bézier curves with the control points at 1/4 and 3/4 of the width.
// A control point at a distance d from the chord moves the middle of the curve by d * 3/4:
// B(1/2) = (P0 + 3 * P1 + 3 * P2 + P3) / 8.
// So the curves start `endpoint` apart and are `midpoint` apart in the middle when their distances differ by
// (midpoint - endpoint) * 4/3.
void drawCurve(DrawContext &dc, const Curve &curve, float depth, float endpoint, float midpoint)
{
    auto [left, leftY] = curve.start;
    auto [right, rightY] = curve.end;
    float width = right - left;

    float outer = depth * 4 / 3;
    float inner = outer - (midpoint - endpoint) * 4 / 3;

    auto yAt = [&](float ratio) { return leftY + (rightY - leftY) * ratio; };
    // A curve above is the one below mirrored at its chord.
    float down = curve.above ? -1 : 1;

    dc.fillPath([&]() {
        dc.moveTo({left, leftY - down * endpoint / 2});
        dc.cubicTo({left + width / 4, yAt(0.25) - down * (endpoint / 2 + outer)},
                   {left + width * 3 / 4, yAt(0.75) - down * (endpoint / 2 + outer)},
                   {right, rightY - down * endpoint / 2});
        dc.lineTo({right, rightY + down * endpoint / 2});
        dc.cubicTo({left + width * 3 / 4, yAt(0.75) + down * (endpoint / 2 - inner)},
                   {left + width / 4, yAt(0.25) + down * (endpoint / 2 - inner)},
                   {left, leftY + down * endpoint / 2});
    });
}

// What drawCurve draws stays within its ends and `depth` + `endpoint` / 2 beyond the chord on its side.
// The outer control points are `endpoint` / 2 + `depth` * 4/3 from the chord, which moves the middle by 3/4 of it.
BBox curveBox(const Curve &curve, float depth, float endpoint)
{
    auto low = std::min(curve.start.y, curve.end.y) - endpoint / 2;
    auto high = std::max(curve.start.y, curve.end.y) + endpoint / 2;
    if (curve.above) {
        high += depth;
    }
    else {
        low -= depth;
    }
    return {{curve.start.x, low}, {curve.end.x, high}};
}

constexpr float TieDepth = 0.5;
constexpr float TupletHookLength = 0.6;

// The space between the symbol of a part and the line at the start of the system.
constexpr float PartSymbolGap = 0.4;
// How far a bracket goes past the outer lines of its staves, before its tips.
constexpr float BracketOverhang = 0.25;

// The em of the names of the parts, which is 3 mm with the staff size of the app.
constexpr float PartNameSize = 2;
// The space between the name of a part and its symbol.
constexpr float PartNameGap = 1;

// Draws a text from `origin`, the left of its baseline.
void drawText(DrawContext &dc, const TextFont &font, std::string_view text, Point origin, float size)
{
    dc.fillPath([&]() {
        auto x = origin.x;
        for (auto *glyph : font.glyphsFor(text)) {
            auto at = [&](Point p) { return Point(x + p.x * size, origin.y + p.y * size); };
            auto visitor = util::overloaded{
                [&](const MoveTo &c) { dc.moveTo(at(c.to)); },
                [&](const LineTo &c) { dc.lineTo(at(c.to)); },
                [&](const ConicTo &c) { dc.curveTo(at(c.control), at(c.to)); },
                [&](const CubicTo &c) { dc.cubicTo(at(c.control1), at(c.control2), at(c.to)); },
            };
            for (auto &command : glyph->path) {
                std::visit(visitor, command);
            }
            x += glyph->advanceWidth * size;
        }
    });
}

// The brace is drawn for one staff, 4 staff spaces high, and grows with the height of its staves.
float braceScale(const Glyph &brace, const PartStart &partStart)
{
    return (partStart.top - partStart.bottom) / brace.bBox.height();
}

float symbolWidth(LayoutContext &ctx, const PartStart &partStart)
{
    switch (partStart.symbol) {
    case PartSymbol::None:
        return 0;
    case PartSymbol::Bracket:
        return ctx.bracketThickness() + PartSymbolGap;
    case PartSymbol::Brace:
        {
            auto &brace = ctx.font->glyphs.at(GlyphID::brace);
            return brace.bBox.width() * braceScale(brace, partStart) + PartSymbolGap;
        }
    }
    throw std::logic_error("Unknown PartSymbol");
}

float symbolsWidth(LayoutContext &ctx, const std::vector<PartStart> &partStarts)
{
    float width = 0;
    for (auto &partStart : partStarts) {
        width = std::max(width, symbolWidth(ctx, partStart));
    }
    return width;
}

// A longer slur bows deeper, within limits that keep short slurs visible and long ones flat.
float slurDepth(const Curve &slur)
{
    constexpr float SlurDepthPerWidth = 0.1;
    constexpr float MinSlurDepth = 0.6;
    constexpr float MaxSlurDepth = 1.5;
    return std::clamp((slur.end.x - slur.start.x) * SlurDepthPerWidth, MinSlurDepth, MaxSlurDepth);
}

}

std::string Layout::name() const
{
    return "Layout";
}

std::string Layout::attributes() const
{
    std::vector<std::string> attrs;
    attrs.push_back(std::format("SW=\"{},{}\" NE=\"{},{}\"", bBox.SW.x, bBox.SW.y, bBox.NE.x, bBox.NE.y));
    if (alignment) {
        attrs.push_back(std::format("x=\"{}\" width=\"{}\" leading=\"{}\"", alignment->x, alignment->width, alignment->leading));
    }
    return util::join(attrs, " ");
}

std::string Layout::description() const
{
    auto b = util::indent_string_builder();

    auto attrs = attributes();
    attrs = attrs.empty() ? attrs : " " + attrs;

    b.appendln("<{}{}{}>", name(), attrs, children.empty() ? "/" : "");
    b.indent([&]() {
        for (auto child : children) {
            b.appendln("{}", child->description());
        }
    });

    if (!children.empty()) {
        b.appendln("</{}>", name());
    }

    return b.str();
}

Point ElementLayout::origin() const
{
    return {bBox.SW.x + leftBearing(), bBox.SW.y + baseline()};
}

std::string PageLayout::name() const
{
    return "PageLayout";
}

std::string SystemLayout::name() const
{
    return "SystemLayout";
}

// Finds the factor k at which the free spaces of the columns, max(0, d * k - o), fill the line,
// where d is the `distance` of a column and o its `occupied`.
// If a set of columns fills the free width T alone, sum(d * k - o) = T, so k = (T + sum(o)) / sum(d).
// This starts with every column, and drops those that k leaves without free space.
// They counted as negative space, so k only falls when they are dropped, and none of them comes back.
void SystemLayout::justify(float width)
{
    std::vector<const Alignment *> stretching;
    float minimumWidth = 0;
    for (auto &child : children) {
        auto &columns = child->as<ColumnsLayout>();
        minimumWidth += columns.widthAt(0);
        // The space after the last column is not part of the width.
        for (auto it = columns.alignments.begin(); it != columns.alignments.end() && std::next(it) != columns.alignments.end(); ++it) {
            auto &alignment = *it->second;
            if (alignment.distance > 0) {
                stretching.push_back(&alignment);
            }
        }
    }
    if (stretching.empty()) {
        return;
    }

    float factor = 0;
    auto freeWidth = width - indent - minimumWidth;
    while (freeWidth > 0 && !stretching.empty()) {
        float distances = 0;
        float occupied = 0;
        for (auto *alignment : stretching) {
            distances += alignment->distance;
            occupied += alignment->occupied;
        }
        factor = (freeWidth + occupied) / distances;
        if (std::erase_if(stretching, [&](auto *alignment) { return alignment->spaceAfter(factor) <= 0; }) == 0) {
            break;
        }
    }
    for (auto &child : children) {
        child->as<ColumnsLayout>().placeColumns(factor);
    }
}

void SystemLayout::arrange()
{
    float x = indent;
    bBox = {};
    for (auto &child : children) {
        auto &columns = child->as<ColumnsLayout>();
        columns.position = {x, 0};
        x += columns.width();
        bBox |= columns.bBox + columns.position;
    }
    for (auto &partStart : partStarts) {
        if (partStart.symbol == PartSymbol::Bracket) {
            auto tip = BracketOverhang + ctx->font->glyphs.at(GlyphID::bracketTop).bBox.height();
            bBox |= BBox{{0, partStart.bottom - tip}, {indent, partStart.top + tip}};
        }
    }
}

float SystemLayout::indentFor(LayoutContext &ctx, const std::vector<PartStart> &partStarts)
{
    float namesWidth = 0;
    for (auto &partStart : partStarts) {
        if (!partStart.name.empty()) {
            namesWidth = std::max(namesWidth, ctx.textFont->width(partStart.name) * PartNameSize + PartNameGap);
        }
    }
    return namesWidth + symbolsWidth(ctx, partStarts);
}

float SystemLayout::topLine() const
{
    auto &header = children.front();
    auto &staff = header->children.front();
    return header->position.y + staff->position.y + staff->as<StaffLayout>().topLine();
}

float SystemLayout::bottomLine() const
{
    auto &header = children.front();
    auto &staff = header->children.back();
    return header->position.y + staff->position.y + staff->as<StaffLayout>().bottomLine();
}

float SystemLayout::headerRight() const
{
    auto &header = children.front()->as<ColumnsLayout>();
    return header.position.x + header.width();
}

float SystemLayout::right() const
{
    auto last = std::ranges::find_if(children | std::views::reverse, [](auto &child) { return child->template is<MeasureLayout>(); });
    auto &measure = (*last)->as<ColumnsLayout>();
    return measure.position.x + measure.width();
}

void SystemLayout::fitConnections()
{
    for (auto &tie : ties) {
        bBox |= curveBox(tie, TieDepth, ctx->tieEndpointThickness());
    }
    for (auto &slur : slurs) {
        bBox |= curveBox(slur, slurDepth(slur), ctx->slurEndpointThickness());
    }
    for (auto &tuplet : tuplets) {
        auto number = tupletNumberSize(tuplet.number);
        if (tuplet.numberOnly) {
            auto middle = (tuplet.left + tuplet.right) / 2;
            bBox |= BBox{{middle - number.width / 2, tuplet.y - number.height / 2}, {middle + number.width / 2, tuplet.y + number.height / 2}};
        }
        else {
            bBox |= BBox{{tuplet.left, tuplet.y - TupletHookLength}, {tuplet.right, tuplet.y + number.height / 2}};
        }
    }
}

Size SystemLayout::tupletNumberSize(int number) const
{
    Size size = {0, 0};
    if (number) {
        for (auto *digit : ctx->glyphsForTupletNumber(number)) {
            size.width += digit->bBox.width();
            size.height = std::max(size.height, digit->bBox.height());
        }
    }
    return size;
}

void SystemLayout::draw(DrawContext &dc) const
{
    for (auto &tie : ties) {
        drawCurve(dc, tie, TieDepth, ctx->tieEndpointThickness(), ctx->tieMidpointThickness());
    }

    for (auto &slur : slurs) {
        drawSlur(dc, slur);
    }
    for (auto &tuplet : tuplets) {
        drawTuplet(dc, tuplet);
    }

    // The line that joins all rows. A system of one row has none.
    if (1 < children.front()->children.size()) {
        dc.save();
        auto thickness = ctx->thinBarlineThickness();
        auto capExtra = ctx->staffLineThickness() / 2;
        dc.setStrokeWidth(thickness);
        dc.strokeLine({indent + thickness / 2, bottomLine() - capExtra}, {indent + thickness / 2, topLine() + capExtra});
        dc.restore();
    }
    for (auto &partStart : partStarts) {
        drawPartStart(dc, partStart);
    }
}

void SystemLayout::drawPartStart(DrawContext &dc, const PartStart &partStart) const
{
    // The names end at one place, left of the widest symbol, and stand in the middle of the rows of their parts.
    if (!partStart.name.empty()) {
        auto &font = *ctx->textFont;
        auto right = indent - symbolsWidth(*ctx, partStarts) - PartNameGap;
        auto baseline = (partStart.top + partStart.bottom - font.capHeight() * PartNameSize) / 2;
        drawText(dc, font, partStart.name, {right - font.width(partStart.name) * PartNameSize, baseline}, PartNameSize);
    }

    auto left = indent - symbolWidth(*ctx, partStart);
    switch (partStart.symbol) {
    case PartSymbol::None:
        return;
    case PartSymbol::Bracket:
        {
            auto thickness = ctx->bracketThickness();
            auto top = partStart.top + BracketOverhang;
            auto bottom = partStart.bottom - BracketOverhang;
            dc.save();
            dc.setStrokeWidth(thickness);
            dc.strokeLine({left + thickness / 2, bottom}, {left + thickness / 2, top});
            dc.restore();
            dc.fillGlyphAt(ctx->font->glyphs.at(GlyphID::bracketTop), {left, top});
            dc.fillGlyphAt(ctx->font->glyphs.at(GlyphID::bracketBottom), {left, bottom});
            return;
        }
    case PartSymbol::Brace:
        {
            auto &brace = ctx->font->glyphs.at(GlyphID::brace);
            auto scale = braceScale(brace, partStart);
            dc.save();
            dc.translate({left, partStart.bottom});
            dc.scale({scale, scale});
            dc.fillGlyphAt(brace, {-brace.bBox.SW.x, -brace.bBox.SW.y});
            dc.restore();
            return;
        }
    }
    throw std::logic_error("Unknown PartSymbol");
}

// The number stands in a gap in the middle of the bracket, centered on its line.
void SystemLayout::drawTuplet(DrawContext &dc, const TupletBracket &tuplet) const
{
    constexpr float NumberGap = 0.3;

    auto digits = tuplet.number ? ctx->glyphsForTupletNumber(tuplet.number) : std::vector<const Glyph *>{};
    auto [numberWidth, numberHeight] = tupletNumberSize(tuplet.number);

    auto middle = (tuplet.left + tuplet.right) / 2;
    auto gapLeft = digits.empty() ? middle : middle - numberWidth / 2 - NumberGap;
    auto gapRight = digits.empty() ? middle : middle + numberWidth / 2 + NumberGap;

    if (!tuplet.numberOnly) {
        dc.save();
        dc.setStrokeWidth(ctx->tupletBracketThickness());
        dc.strokeLine({tuplet.left, tuplet.y}, {gapLeft, tuplet.y});
        dc.strokeLine({gapRight, tuplet.y}, {tuplet.right, tuplet.y});
        if (tuplet.leftHook) {
            dc.strokeLine({tuplet.left, tuplet.y}, {tuplet.left, tuplet.y - TupletHookLength});
        }
        if (tuplet.rightHook) {
            dc.strokeLine({tuplet.right, tuplet.y}, {tuplet.right, tuplet.y - TupletHookLength});
        }
        dc.restore();
    }

    auto x = middle - numberWidth / 2;
    for (auto *digit : digits) {
        dc.fillGlyphAt(*digit, {x - digit->bBox.SW.x, tuplet.y - numberHeight / 2 - digit->bBox.SW.y});
        x += digit->bBox.width();
    }
}

void SystemLayout::drawSlur(DrawContext &dc, const Curve &slur) const
{
    drawCurve(dc, slur, slurDepth(slur), ctx->slurEndpointThickness(), ctx->slurMidpointThickness());
}

float ColumnsLayout::widthAt(float factor) const
{
    auto result = width();
    // The space after the last column is not part of the width.
    for (auto it = alignments.begin(); it != alignments.end() && std::next(it) != alignments.end(); ++it) {
        result += it->second->spaceAfter(factor) - it->second->spaceAfter(distanceFactor);
    }
    return result;
}

void ColumnsLayout::placeColumns(float factor)
{
    distanceFactor = factor;

    std::map<AlignmentKey, float> moves;
    float x = 0;
    for (auto &[key, alignment] : alignments) {
        auto newX = x + alignment->margin.left;
        moves[key] = newX - alignment->x;
        alignment->x = newX;
        x = alignment->x + alignment->width + alignment->margin.right + alignment->spaceAfter(factor);
    }

    auto fit = [](Layout &layout, float width) {
        auto minYs = layout.children | std::views::transform([](auto &l) { return l->position.y + l->bBox.SW.y; });
        auto maxYs = layout.children | std::views::transform([](auto &l) { return l->position.y + l->bBox.NE.y; });
        layout.bBox = {{0, std::ranges::min(minYs)}, {width, std::ranges::max(maxYs)}};
    };

    for (auto &staff : children) {
        for (auto &element : staff->children) {
            element->bBox += Point(moves.at(element->alignment->key()), 0);
            if (element->is<RestLayout>() && element->as<RestLayout>().fillsMeasure) {
                centerInMeasure(*element);
            }
        }
        staff->as<StaffLayout>().placeBeams();
        // A tab staff has no key signature, so its row of a courtesy key signature is empty.
        if (staff->children.empty()) {
            auto &staffLayout = staff->as<StaffLayout>();
            staff->bBox = {{0, staffLayout.bottomLine()}, {width(), staffLayout.topLine()}};
        }
        else {
            fit(*staff, width());
        }
    }
    fit(*this, width());
}

// A whole rest for an empty measure stands in the middle, between what is before its column, such as a time signature, and the barline.
// Its column stays where a note at the start would be, for the other staves and the cursor.
void ColumnsLayout::centerInMeasure(Layout &element) const
{
    auto column = alignments.find(element.alignment->key());
    auto left = 0.0f;
    if (column != alignments.begin()) {
        auto &before = *std::prev(column)->second;
        left = before.x + before.width + before.margin.right;
    }
    auto barline = std::ranges::find_if(alignments, [](auto &entry) { return entry.first.second == AlignmentType::Barline; });
    auto right = barline == alignments.end() ? width() : barline->second->x;
    auto center = (element.bBox.SW.x + element.bBox.NE.x) / 2;
    element.bBox += Point((left + right) / 2 - center, 0);
}

std::string MeasureLayout::name() const
{
    return "MeasureLayout";
}

void MeasureLayout::draw(DrawContext &dc) const
{
    dc.save();
    for (std::size_t i = 0; i + 1 < children.size(); ++i) {
        auto &above = children[i]->as<StaffLayout>();
        auto &below = children[i + 1]->as<StaffLayout>();
        if (above.partIndex != below.partIndex) {
            continue;
        }
        auto top = above.position.y + above.bottomLine();
        auto bottom = below.position.y + below.topLine();
        for (auto &element : above.children) {
            if (!element->is<BarlineLayout>()) {
                continue;
            }
            auto left = element->as<BarlineLayout>().origin().x;
            for (auto [x, thickness] : ctx->barlineLines(element->as<BarlineLayout>().barline->barline)) {
                dc.setStrokeWidth(thickness);
                auto center = left + x + thickness / 2;
                dc.strokeLine({center, bottom}, {center, top});
            }
        }
    }
    dc.restore();
}

std::string SystemHeaderLayout::name() const
{
    return "SystemHeaderLayout";
}

// A measure ends at its barline, and the first column of the next measure keeps its distance from it.
// A header has no barline at its end, so it keeps the right margin of its last column.
float SystemHeaderLayout::width() const
{
    if (alignments.empty()) {
        return 0;
    }
    return ColumnsLayout::width() + alignments.rbegin()->second->margin.right;
}

std::string SystemCourtesyLayout::name() const
{
    return "SystemCourtesyLayout";
}

// The staff lines go on a little after the courtesy key signature, as after a header.
float SystemCourtesyLayout::width() const
{
    if (alignments.empty()) {
        return 0;
    }
    return ColumnsLayout::width() + alignments.rbegin()->second->margin.right;
}

float ColumnsLayout::width() const
{
    if (alignments.empty()) {
        return 0;
    }

    auto lastAlignment = alignments.rbegin()->second;
    return lastAlignment->x + lastAlignment->width;
}

std::string StaffLayout::name() const
{
    return "StaffLayout";
}

std::string StaffLayout::attributes() const
{
    if (row == StaffRow::Tab) {
        return std::format("{} row=\"tab\" strings=\"{}\"", Layout::attributes(), stringCount);
    }
    return Layout::attributes();
}

float StaffLayout::topLine() const
{
    return 3;
}

float StaffLayout::bottomLine() const
{
    return row == StaffRow::Tab ? ctx->yForString(stringCount) : -1;
}

float StaffLayout::middle() const
{
    return (topLine() + bottomLine()) / 2;
}

void StaffLayout::draw(DrawContext &dc) const
{
    dc.save();

    dc.setStrokeWidth(ctx->staffLineThickness());

    if (row == StaffRow::Standard) {
        for (float y : {-1, 0, 1, 2, 3}) {
            dc.strokeLine({0, y}, {bBox.width(), y});
        }
    }
    else {
        for (int string = 1; string <= stringCount; ++string) {
            drawString(dc, string);
        }
    }

    dc.restore();

    for (auto &beam : beams) {
        beam->draw(dc);
    }
}

void StaffLayout::placeBeams()
{
    for (auto &beam : beams) {
        beam->place();
        for (auto &noteEvent : beam->noteEvents) {
            noteEvent->fitStem(beam->yAt(noteEvent->stemPosition()));
        }
    }
}

void StaffLayout::drawString(DrawContext &dc, int string) const
{
    auto y = ctx->yForString(string);
    auto gaps = fretGaps();
    float x = 0;
    for (auto [left, right] : gaps[string]) {
        if (x < left) {
            dc.strokeLine({x, y}, {left, y});
        }
        x = std::max(x, right);
    }
    if (x < bBox.width()) {
        dc.strokeLine({x, y}, {bBox.width(), y});
    }
}

// The line stops a little before and after each fret, so that the digits stand clear of it.
std::map<int, std::vector<std::pair<float, float>>> StaffLayout::fretGaps() const
{
    constexpr float Gap = 0.15;

    std::map<int, std::vector<std::pair<float, float>>> gaps;
    for (auto &child : children) {
        if (!child->is<TabNoteEventLayout>()) {
            continue;
        }
        auto x = child->as<TabNoteEventLayout>().origin().x;
        for (auto &grandchild : child->children) {
            auto &fret = grandchild->as<FretLayout>();
            gaps[fret.string].emplace_back(x + fret.bBox.SW.x - Gap, x + fret.bBox.NE.x + Gap);
        }
    }
    for (auto &[_, ranges] : gaps) {
        std::ranges::sort(ranges);
    }
    return gaps;
}

std::string TimeSignatureLayout::name() const
{
    return "TimeSignatureLayout";
}

ID TimeSignatureLayout::modelID() const
{
    return timeSignature->id;
}

AlignmentKey TimeSignatureLayout::alignmentKey() const
{
    // A time signature always starts its measure.
    return {Fraction::zero(), AlignmentType::TimeSignature};
}

Margin TimeSignatureLayout::margin() const
{
    return {DefaultMargin, DefaultMargin};
}

void TimeSignatureLayout::measure()
{
    bBox = {};
    for (auto &digit : placedDigits()) {
        bBox |= digit.glyph->bBox + digit.origin;
    }
}

void TimeSignatureLayout::draw(DrawContext &dc) const
{
    for (auto &digit : placedDigits()) {
        dc.fillGlyphAt(*digit.glyph, digit.origin);
    }
}

// The count stands in the upper half of the staff and the unit in the lower half.
// The narrower of the two numbers is centered over the wider one.
std::vector<TimeSignatureLayout::PlacedDigit> TimeSignatureLayout::placedDigits() const
{
    auto widthOf = [](const std::vector<const Glyph *> &digits) {
        float width = 0;
        for (auto *digit : digits) {
            width += digit->advanceWidth;
        }
        return width;
    };

    auto width = std::max(widthOf(countDigits), widthOf(unitDigits));

    std::vector<PlacedDigit> placed;
    auto place = [&](const std::vector<const Glyph *> &digits, float y) {
        float x = (width - widthOf(digits)) / 2;
        for (auto *digit : digits) {
            placed.push_back({digit, {x, y}});
            x += digit->advanceWidth;
        }
    };
    auto middle = staffOf(*this).middle();
    place(countDigits, middle + 1);
    place(unitDigits, middle - 1);
    return placed;
}

std::string BarlineLayout::name() const
{
    return "BarlineLayout";
}

ID BarlineLayout::modelID() const
{
    return barline->id;
}

AlignmentKey BarlineLayout::alignmentKey() const
{
    return {time, AlignmentType::Barline};
}

Margin BarlineLayout::margin() const
{
    return {DefaultMargin, DefaultMargin};
}

void BarlineLayout::measure()
{
    auto &staff = staffOf(*this);
    auto [x, thickness] = ctx->barlineLines(barline->barline).back();
    bBox = {{0, staff.bottomLine()}, {x + thickness, staff.topLine()}};
}

void BarlineLayout::draw(DrawContext &dc) const
{
    dc.save();

    auto capExtra = ctx->staffLineThickness() / 2;
    auto &staff = staffOf(*this);
    for (auto [x, thickness] : ctx->barlineLines(barline->barline)) {
        dc.setStrokeWidth(thickness);
        auto center = x + thickness / 2;
        dc.strokeLine({center, staff.bottomLine() - capExtra}, {center, staff.topLine() + capExtra});
    }

    dc.restore();
}

std::string ClefEventLayout::name() const
{
    return "ClefEventLayout";
}

ID ClefEventLayout::modelID() const
{
    return id;
}

AlignmentKey ClefEventLayout::alignmentKey() const
{
    return {time, AlignmentType::ClefEvent};
}

Margin ClefEventLayout::margin() const
{
    return {DefaultMargin, DefaultMargin};
}

float ClefEventLayout::leftBearing() const
{
    return clefMiddle(glyph) - glyph.bBox.SW.x;
}

void ClefEventLayout::measure()
{
    bBox = glyph.bBox + Point(-clefMiddle(glyph), ctx->yForStaffPosition(staffPosition));
}

void ClefEventLayout::draw(DrawContext &dc) const
{
    dc.fillGlyphAt(glyph, {-clefMiddle(glyph), 0});
}

// The origin of a SMuFL clef glyph is on the line that the clef marks.
float ClefEventLayout::baseline() const
{
    return -glyph.bBox.SW.y;
}

std::string KeySignatureLayout::name() const
{
    return "KeySignatureLayout";
}

ID KeySignatureLayout::modelID() const
{
    return id;
}

AlignmentKey KeySignatureLayout::alignmentKey() const
{
    return {time, AlignmentType::KeySignature};
}

Margin KeySignatureLayout::margin() const
{
    return {DefaultMargin, DefaultMargin};
}

std::vector<KeySignatureLayout::Sign> KeySignatureLayout::signs() const
{
    constexpr float Gap = 0.15;
    constexpr float NaturalsGap = 0.5;

    std::vector<Sign> signs;
    float x = 0;
    auto &natural = ctx->font->glyphs.at(GlyphID::accidentalNatural);
    for (auto staffPosition : naturalStaffPositions) {
        signs.push_back({natural, {x, ctx->yForStaffPosition(staffPosition)}});
        x += natural.bBox.width() + Gap;
    }
    if (!naturalStaffPositions.empty()) {
        x += NaturalsGap - Gap;
    }
    for (auto staffPosition : staffPositions) {
        signs.push_back({glyph, {x, ctx->yForStaffPosition(staffPosition)}});
        x += glyph.bBox.width() + Gap;
    }
    return signs;
}

void KeySignatureLayout::measure()
{
    bBox = {};
    for (auto &sign : signs()) {
        bBox |= sign.glyph.bBox + sign.origin;
    }
}

void KeySignatureLayout::draw(DrawContext &dc) const
{
    for (auto &sign : signs()) {
        dc.fillGlyphAt(sign.glyph, sign.origin);
    }
}

ID StemmedLayout::modelID() const
{
    return noteEvent->id;
}

AlignmentKey StemmedLayout::alignmentKey() const
{
    return {time, AlignmentType::NoteEvent};
}

Margin StemmedLayout::margin() const
{
    return marginOfVoiceEvent(time);
}

Fraction StemmedLayout::length() const
{
    return duration.time;
}

void StemmedLayout::measure()
{
    bBox = measureNotes();
    if (!hasStem()) {
        return;
    }

    // The stem and the flag are in the box, so that the column leaves room for the flag, and the system for the stem.
    auto halfThickness = ctx->stemThickness() / 2;
    auto flag = this->flag();
    auto [bottom, top] = std::minmax({stemStart(), flag ? stemEnd() + flag->stemAnchor.y : stemEnd()});
    bBox |= BBox{{stemX() - halfThickness, bottom}, {stemX() + halfThickness, top}};
    if (flag) {
        bBox |= ctx->font->glyphs.at(flag->glyph).bBox + Point(stemX() - halfThickness - flag->stemAnchor.x, stemEnd());
    }
}

// It draws in the coordinates of its staff, with x from the origin.
void StemmedLayout::draw(DrawContext &dc) const
{
    if (!hasStem()) {
        return;
    }

    // SMuFL: flags are registered so that "y=0 represents the end of a stem drawn at its normal length",
    // and the y of stemUpNW or stemDownSW is the amount by which the stem should be lengthened
    // "in order to ensure a good connection with a flag". The x of the anchor is the left edge of the stem.
    // https://smufl.formats.music/latest/specification/glyphswithanchors.html
    auto halfThickness = ctx->stemThickness() / 2;
    auto flag = this->flag();

    dc.save();
    dc.setStrokeWidth(ctx->stemThickness());
    dc.strokeLine({stemX(), stemStart()}, {stemX(), flag ? stemEnd() + flag->stemAnchor.y : stemEnd()});
    if (flag) {
        dc.fillGlyphAt(ctx->font->glyphs.at(flag->glyph), {stemX() - halfThickness - flag->stemAnchor.x, stemEnd()});
    }
    dc.restore();
}

// More than one voice: up for voices 1 and 3, and down for 2 and 4.
// One voice: the note furthest from the middle of the staff decides, and a chord as far above it as below has its stem down.
bool StemmedLayout::stemUp() const
{
    if (auto beam = this->beam.lock()) {
        return beam->stemUp();
    }
    if (multipleVoices) {
        return voiceIndex % 2 == 0;
    }
    return highestY() - middleY() < middleY() - lowestY();
}

float StemmedLayout::top() const
{
    return bBox.NE.y;
}

float StemmedLayout::bottom() const
{
    return bBox.SW.y;
}

float StemmedLayout::stemPosition() const
{
    return origin().x + stemX();
}

float StemmedLayout::middleY() const
{
    return staffOf(*this).middle();
}

void StemmedLayout::fitStem(float y)
{
    beamY = y;
    auto x = origin().x;
    measure();
    bBox += Point(x, 0);
}

// A whole note and longer have no stem.
bool StemmedLayout::hasStem() const
{
    return duration.base < NoteValueBase::whole;
}

// A stem with a beam ends at the beam.
// Another one reaches at least the middle of the staff, so that the stem of a note on ledger lines does not stand off the staff.
float StemmedLayout::stemEnd() const
{
    if (beamY) {
        return *beamY;
    }
    if (stemUp()) {
        return std::max(highestY() + StemLength, middleY());
    }
    return std::min(lowestY() - StemLength, middleY());
}

std::optional<LayoutContext::Flag> StemmedLayout::flag() const
{
    return beam.expired() ? ctx->flagFor(duration.base, stemUp()) : std::nullopt;
}

std::string NoteEventLayout::name() const
{
    return "NoteEventLayout";
}

float NoteEventLayout::leftBearing() const
{
    float bearing = 0;
    for (auto &child : children) {
        bearing = std::max(bearing, child->as<NoteLayout>().leftBearing());
    }
    return bearing;
}

// Accidentals whose notes are closer than a seventh would touch, so they go into columns further to the left.
// Each accidental takes the rightmost column where it fits, from the top note down.
// TODO: Engrave the stack as Gould describes in "Behind Bars", alternating the outer notes.
void NoteEventLayout::placeAccidentals()
{
    constexpr float NoteGap = 0.2;
    constexpr float ColumnGap = 0.1;
    constexpr int MinDistance = 6;

    std::vector<NoteLayout *> notes;
    for (auto &child : children) {
        auto &note = child->as<NoteLayout>();
        if (note.accidental) {
            notes.push_back(&note);
        }
    }
    std::ranges::sort(notes, std::greater{}, &NoteLayout::staffPosition);

    struct Column {
        std::vector<NoteLayout *> notes;
        float width = 0;
    };
    std::vector<Column> columns;
    for (auto *note : notes) {
        auto fits = [&](const Column &column) {
            return std::ranges::all_of(column.notes, [&](auto *other) { return MinDistance <= std::abs(other->staffPosition - note->staffPosition); });
        };
        auto it = std::ranges::find_if(columns, fits);
        if (it == columns.end()) {
            it = columns.insert(columns.end(), Column{});
        }
        it->notes.push_back(note);
        it->width = std::max(it->width, note->accidental->bBox.width());
    }

    // Each column is right-aligned, so its accidentals stand close to the notes.
    // The ledger lines of a chord reach out from the noteheads, and the accidentals stay clear of them.
    auto hasLedgerLines = std::ranges::any_of(children, [](auto &child) { return 6 <= std::abs(child->template as<NoteLayout>().staffPosition); });
    float right = -NoteGap - (hasLedgerLines ? ctx->legerLineExtension() : 0);
    for (auto &column : columns) {
        for (auto *note : column.notes) {
            note->accidentalX = right - note->accidental->bBox.NE.x;
        }
        right -= column.width + ColumnGap;
    }
}

BBox NoteEventLayout::measureNotes()
{
    placeAccidentals();

    BBox box;
    for (auto &child : children) {
        auto &note = child->as<NoteLayout>();
        note.measure();
        box |= note.bBox;
    }
    return box;
}

// SMuFL: stemUpSE and stemDownNW of a notehead are where the stem meets it, as the outer corner of the stem.
Point NoteEventLayout::stemAnchor() const
{
    auto &anchors = ctx->font->glyphsWithAnchors;
    auto half = duration.base == NoteValueBase::half;
    if (stemUp()) {
        return half ? anchors.noteheadHalf.stemUpSE : anchors.noteheadBlack.stemUpSE;
    }
    return half ? anchors.noteheadHalf.stemDownNW : anchors.noteheadBlack.stemDownNW;
}

// The middle of the stem, which stands inside the outer corner of the anchor.
float NoteEventLayout::stemX() const
{
    auto halfThickness = ctx->stemThickness() / 2;
    return stemUp() ? stemAnchor().x - halfThickness : stemAnchor().x + halfThickness;
}

float NoteEventLayout::stemStart() const
{
    return (stemUp() ? lowestY() : highestY()) + stemAnchor().y;
}

// More than one voice: on the side of the stems, away from the other voice.
// One voice: on the side of the noteheads.
// TODO: Split the ties of a chord, the upper notes above and the lower below.
bool NoteEventLayout::curvesAbove() const
{
    return multipleVoices ? stemUp() : !stemUp();
}

Point NoteEventLayout::slurPoint(bool above) const
{
    constexpr float Gap = 0.25;

    auto staffPosition = above ? highestStaffPosition() : lowestStaffPosition();
    auto it = std::ranges::find(children, staffPosition, [](auto &child) { return child->template as<NoteLayout>().staffPosition; });
    auto &note = (*it)->as<NoteLayout>();
    auto &box = note.glyph.bBox;
    auto x = origin().x + note.origin().x + box.SW.x + box.width() / 2;
    return {x, above ? top() + Gap : bottom() - Gap};
}

float NoteEventLayout::highestY() const
{
    return ctx->yForStaffPosition(highestStaffPosition());
}

float NoteEventLayout::lowestY() const
{
    return ctx->yForStaffPosition(lowestStaffPosition());
}

int NoteEventLayout::highestStaffPosition() const
{
    return std::ranges::max(children | std::views::transform([](auto &child) { return child->template as<NoteLayout>().staffPosition; }));
}

int NoteEventLayout::lowestStaffPosition() const
{
    return std::ranges::min(children | std::views::transform([](auto &child) { return child->template as<NoteLayout>().staffPosition; }));
}

std::string TabClefLayout::name() const
{
    return "TabClefLayout";
}

ID TabClefLayout::modelID() const
{
    return ID::zero();
}

AlignmentKey TabClefLayout::alignmentKey() const
{
    return {Fraction::zero(), AlignmentType::ClefEvent};
}

Margin TabClefLayout::margin() const
{
    return {DefaultMargin, DefaultMargin};
}

// The origin of a SMuFL tab clef is in the middle of the glyph, which stands in the middle of the staff.
float TabClefLayout::y() const
{
    return staffOf(*this).middle();
}

float TabClefLayout::leftBearing() const
{
    return clefMiddle(glyph) - glyph.bBox.SW.x;
}

void TabClefLayout::measure()
{
    bBox = glyph.bBox + Point(-clefMiddle(glyph), y());
}

void TabClefLayout::draw(DrawContext &dc) const
{
    dc.fillGlyphAt(glyph, {-clefMiddle(glyph), 0});
}

float TabClefLayout::baseline() const
{
    return -glyph.bBox.SW.y;
}

std::string TabNoteEventLayout::name() const
{
    return "TabNoteEventLayout";
}

// A fret can reach left of the origin, or start right of it, as it is centered under the notehead.
float TabNoteEventLayout::leftBearing() const
{
    return std::ranges::max(children | std::views::transform([](auto &child) { return child->template as<FretLayout>().leftBearing(); }));
}

BBox TabNoteEventLayout::measureNotes()
{
    BBox box;
    for (auto &child : children) {
        auto &fret = child->as<FretLayout>();
        fret.measure();
        box |= fret.bBox;
    }
    return box;
}

float TabNoteEventLayout::centerX() const
{
    auto &notehead = ctx->glyphFor(duration.base).bBox;
    return (notehead.SW.x + notehead.NE.x) / 2;
}

bool TabNoteEventLayout::circlesFrets() const
{
    return NoteValueBase::half <= duration.base;
}

float TabNoteEventLayout::stemX() const
{
    return centerX();
}

// The stem starts just outside the outer fret on its side, so it does not cross the frets of a chord.
float TabNoteEventLayout::stemStart() const
{
    constexpr float Gap = 0.15;
    if (stemUp()) {
        return std::ranges::max(children | std::views::transform([](auto &child) { return child->bBox.NE.y; })) + Gap;
    }
    return std::ranges::min(children | std::views::transform([](auto &child) { return child->bBox.SW.y; })) - Gap;
}

float TabNoteEventLayout::highestY() const
{
    return std::ranges::max(children | std::views::transform([&](auto &child) { return ctx->yForString(child->template as<FretLayout>().string); }));
}

float TabNoteEventLayout::lowestY() const
{
    return std::ranges::min(children | std::views::transform([&](auto &child) { return ctx->yForString(child->template as<FretLayout>().string); }));
}

std::string FretLayout::name() const
{
    return "FretLayout";
}

ID FretLayout::modelID() const
{
    return note->id;
}

AlignmentKey FretLayout::alignmentKey() const
{
    return parent.lock()->as<TabNoteEventLayout>().alignmentKey();
}

const TabNoteEventLayout &FretLayout::noteEvent() const
{
    return parent.lock()->as<TabNoteEventLayout>();
}

std::vector<FretLayout::PlacedDigit> FretLayout::placedDigits() const
{
    std::vector<PlacedDigit> placed;
    float x = 0;
    BBox box;
    for (auto *digit : digits) {
        placed.push_back({digit, {x, 0}});
        box |= digit->bBox + Point(x, 0);
        x += digit->advanceWidth;
    }

    Point shift = {noteEvent().centerX() - (box.SW.x + box.NE.x) / 2, -(box.SW.y + box.NE.y) / 2};
    for (auto &digit : placed) {
        digit.origin += shift;
    }
    return placed;
}

BBox FretLayout::digitsBox() const
{
    BBox box;
    for (auto &digit : placedDigits()) {
        box |= digit.glyph->bBox + digit.origin;
    }
    return box;
}

// A circle around one digit, and an ellipse as high around two.
std::optional<FretLayout::Circle> FretLayout::circle() const
{
    // The circles of two strings next to each other stay apart, 1.5 staff spaces from center to center.
    constexpr float Padding = 0.15;
    if (!noteEvent().circlesFrets()) {
        return std::nullopt;
    }
    auto digits = digitsBox();
    auto radiusY = digits.height() / 2 + Padding;
    auto radiusX = std::max(digits.width() / 2 + Padding, radiusY);
    return Circle{{(digits.SW.x + digits.NE.x) / 2, (digits.SW.y + digits.NE.y) / 2}, radiusX, radiusY};
}

BBox FretLayout::box() const
{
    auto box = digitsBox();
    if (auto circle = this->circle()) {
        auto thickness = ctx->stemThickness();
        box |= BBox{{circle->center.x - circle->radiusX - thickness / 2, circle->center.y - circle->radiusY - thickness / 2},
                    {circle->center.x + circle->radiusX + thickness / 2, circle->center.y + circle->radiusY + thickness / 2}};
    }
    box.NE.x += dotsWidth(*ctx, noteEvent().duration.dots);
    return box;
}

float FretLayout::leftBearing() const
{
    return -box().SW.x;
}

void FretLayout::measure()
{
    bBox = box() + Point(0, ctx->yForString(string));
}

void FretLayout::draw(DrawContext &dc) const
{
    for (auto &digit : placedDigits()) {
        dc.fillGlyphAt(*digit.glyph, digit.origin);
    }

    // The circle is a ring between two ellipses, as DrawContext strokes only lines.
    if (auto circle = this->circle()) {
        auto half = ctx->stemThickness() / 2;
        dc.fillPath([&]() {
            addEllipse(dc, circle->center, circle->radiusX + half, circle->radiusY + half, false);
            addEllipse(dc, circle->center, circle->radiusX - half, circle->radiusY - half, true);
        });
    }

    // The dots stand on the line of the string, which stops around them as around the fret.
    auto right = circle() ? circle()->center.x + circle()->radiusX + ctx->stemThickness() / 2 : digitsBox().NE.x;
    drawDots(dc, *ctx, right, 0, noteEvent().duration.dots);
}

// The origin is on the line of the string.
float FretLayout::baseline() const
{
    return ctx->yForString(string) - bBox.SW.y;
}

std::string RestLayout::name() const
{
    return "RestLayout";
}

ID RestLayout::modelID() const
{
    return ID::zero();
}

// Rests share the columns of the note events, so the staves stay aligned and the cursor finds them.
AlignmentKey RestLayout::alignmentKey() const
{
    return {time, AlignmentType::NoteEvent};
}

Margin RestLayout::margin() const
{
    return marginOfVoiceEvent(time);
}

Fraction RestLayout::length() const
{
    return duration.time;
}

// The origins of the SMuFL rest glyphs are on the line that the rest is written on:
// the whole rest hangs from the fourth line, and the others stand on or around the middle line.
// On a tab staff, the whole rest also hangs from the line above the middle, and the half rest stands on the middle line.
// With an even number of strings there is no middle line, and the half rest stands on the line below the middle, so that the two rests still differ.
// The other rests are centered on the middle.
float RestLayout::y() const
{
    auto &staff = staffOf(*this);
    if (staff.row == StaffRow::Standard) {
        return ctx->yForStaffPosition(duration.base == NoteValueBase::whole ? 2 : 0);
    }

    auto middle = staff.middle();
    switch (duration.base) {
    case NoteValueBase::whole:
        return ctx->yForString(staff.stringCount / 2);
    case NoteValueBase::half:
        return ctx->yForString(staff.stringCount / 2 + 1);
    default:
        return middle - (glyph.bBox.SW.y + glyph.bBox.NE.y) / 2;
    }
}

void RestLayout::measure()
{
    bBox = glyph.bBox + Point(0, y());
    bBox.NE.x += dotsWidth(*ctx, duration.dots);
}

void RestLayout::draw(DrawContext &dc) const
{
    dc.fillGlyphAt(glyph, {0, 0});

    // The dots of every rest are half a staff space above the middle of the staff, in the space above the middle line of a five-line staff.
    drawDots(dc, *ctx, glyph.bBox.NE.x, staffOf(*this).middle() + 0.5f - y(), duration.dots);
}

float RestLayout::baseline() const
{
    return -glyph.bBox.SW.y;
}

std::string NoteLayout::name() const
{
    return "NoteLayout";
}

ID NoteLayout::modelID() const
{
    return note->id;
}

AlignmentKey NoteLayout::alignmentKey() const
{
    return parent.lock()->as<NoteEventLayout>().alignmentKey();
}

float NoteLayout::leftBearing() const
{
    return accidental ? -(accidentalX + accidental->bBox.SW.x) : 0;
}

void NoteLayout::measure()
{
    auto y = ctx->yForStaffPosition(staffPosition);
    bBox = glyph.bBox + Point(0, y);
    bBox.NE.x += dotsWidth(*ctx, duration().dots);
    if (accidental) {
        bBox |= accidental->bBox + Point(accidentalX, y);
    }
}

void NoteLayout::draw(DrawContext &dc) const
{
    dc.save();

    dc.fillGlyphAt(glyph, {0, 0});
    if (accidental) {
        dc.fillGlyphAt(*accidental, {accidentalX, 0});
    }

    // The staff lines are at the even staff positions from -4 to 4.
    // Ledger lines continue them outward, up to the note.
    if (std::abs(staffPosition) >= 6) {
        float ledgerLineLeft = glyph.bBox.SW.x - ctx->legerLineExtension();
        float ledgerLineRight = glyph.bBox.NE.x + ctx->legerLineExtension();
        int direction = staffPosition > 0 ? 1 : -1;

        dc.setStrokeWidth(ctx->legerLineThickness());
        for (int position = 6 * direction; std::abs(position) <= std::abs(staffPosition); position += 2 * direction) {
            float y = (position - staffPosition) * 0.5;
            dc.strokeLine({ledgerLineLeft, y}, {ledgerLineRight, y});
        }
    }

    // A dot on a line would be hard to read, so it moves up into the space above.
    bool onLine = staffPosition % 2 == 0;
    drawDots(dc, *ctx, glyph.bBox.NE.x, onLine ? 0.5 : 0, duration().dots);

    dc.restore();
}

// The origin is on the staff position of the note. An accidental can reach below the notehead.
float NoteLayout::baseline() const
{
    return ctx->yForStaffPosition(staffPosition) - bBox.SW.y;
}

constexpr float TieNoteGap = 0.15;
constexpr float TieFromMiddle = 0.4;

Point NoteLayout::tieStart(bool above) const
{
    return {glyph.bBox.NE.x + dotsWidth(*ctx, duration().dots) + TieNoteGap, above ? TieFromMiddle : -TieFromMiddle};
}

Point NoteLayout::tieEnd(bool above) const
{
    return {glyph.bBox.SW.x - TieNoteGap, above ? TieFromMiddle : -TieFromMiddle};
}

const NoteValue &NoteLayout::duration() const
{
    return parent.lock()->as<NoteEventLayout>().duration;
}
