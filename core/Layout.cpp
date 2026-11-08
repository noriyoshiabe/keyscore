#include "Layout.h"

#include "Document.h"
#include "DrawContext.h"
#include "LayoutContext.h"
#include "MusicFont.h"
#include "Type.h"
#include "Util.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <format>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <vector>

constexpr float DefaultMargin = 0.5;
constexpr float StemLength = 3.5;
constexpr float DefaultNoteSpacing = 4;
constexpr float SpacingFactor = 0.6;
constexpr float DotGap = 0.25;

namespace {

float dotsWidth(const LayoutContext &ctx, int dots)
{
    return dots * (DotGap + ctx.font->glyphs.at(GlyphID::augmentationDot).bBox.width());
}

Margin marginOfVoiceEvent(Fraction time)
{
    if (time == Fraction::zero()) {
        return {DefaultMargin * 2, 0};
    }
    return {};
}

Spring springOfVoiceEvent(const NoteValue &duration)
{
    return {0, DefaultNoteSpacing * std::pow(duration.time.toFloat(), SpacingFactor)};
}

// Draws the dots from `left` to the right, centered on y.
void drawDots(DrawContext &dc, const LayoutContext &ctx, float left, float y, int dots)
{
    auto &glyph = ctx.font->glyphs.at(GlyphID::augmentationDot);
    for (int i = 0; i < dots; ++i) {
        dc.fillGlyphAt(glyph, {left + DotGap + i * (DotGap + glyph.bBox.width()), y});
    }
}

// A tie or a slur bows down by `depth` between its ends.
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

    dc.fillPath([&]() {
        dc.moveTo({left, leftY - endpoint / 2});
        dc.cubicTo({left + width / 4, yAt(0.25) - endpoint / 2 - outer},
                   {left + width * 3 / 4, yAt(0.75) - endpoint / 2 - outer},
                   {right, rightY - endpoint / 2});
        dc.lineTo({right, rightY + endpoint / 2});
        dc.cubicTo({left + width * 3 / 4, yAt(0.75) + endpoint / 2 - inner},
                   {left + width / 4, yAt(0.25) + endpoint / 2 - inner},
                   {left, leftY + endpoint / 2});
    });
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

// The width of a measure grows by springLength() for each unit of springFactor.
// So the natural width W, at a factor of 1, becomes `width` at the factor 1 + (width - W) / S, where S is the sum of springLength().
void SystemLayout::justify(float width)
{
    float natural = 0;
    float springs = 0;
    for (auto &child : children) {
        auto &columns = child->as<ColumnsLayout>();
        natural += columns.naturalWidth();
        springs += columns.springLength();
    }
    if (springs <= 0) {
        return;
    }

    auto factor = std::max(0.0f, 1 + (width - natural) / springs);
    for (auto &child : children) {
        child->as<ColumnsLayout>().placeColumns(factor);
    }
}

void SystemLayout::arrange()
{
    float x = 0;
    bBox = {};
    for (auto &child : children) {
        auto &columns = child->as<ColumnsLayout>();
        columns.position = {x, 0};
        x += columns.width();
        bBox |= columns.bBox + columns.position;
    }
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

void SystemLayout::draw(DrawContext &dc) const
{
    constexpr float TieDepth = 0.5;
    for (auto &tie : ties) {
        drawCurve(dc, tie, TieDepth, ctx->tieEndpointThickness(), ctx->tieMidpointThickness());
    }

    for (auto &slur : slurs) {
        drawSlur(dc, slur);
    }
    for (auto &tuplet : tuplets) {
        drawTuplet(dc, tuplet);
    }
}

// The number stands in a gap in the middle of the bracket, centered on its line.
void SystemLayout::drawTuplet(DrawContext &dc, const TupletBracket &tuplet) const
{
    constexpr float HookLength = 0.6;
    constexpr float NumberGap = 0.3;

    auto digits = tuplet.number ? ctx->glyphsForTupletNumber(tuplet.number) : std::vector<const Glyph *>{};
    float numberWidth = 0;
    float numberHeight = 0;
    for (auto *digit : digits) {
        numberWidth += digit->bBox.width();
        numberHeight = std::max(numberHeight, digit->bBox.height());
    }

    auto middle = (tuplet.left + tuplet.right) / 2;
    auto gapLeft = digits.empty() ? middle : middle - numberWidth / 2 - NumberGap;
    auto gapRight = digits.empty() ? middle : middle + numberWidth / 2 + NumberGap;

    dc.save();
    dc.setStrokeWidth(ctx->tupletBracketThickness());
    dc.strokeLine({tuplet.left, tuplet.y}, {gapLeft, tuplet.y});
    dc.strokeLine({gapRight, tuplet.y}, {tuplet.right, tuplet.y});
    if (tuplet.leftHook) {
        dc.strokeLine({tuplet.left, tuplet.y}, {tuplet.left, tuplet.y - HookLength});
    }
    if (tuplet.rightHook) {
        dc.strokeLine({tuplet.right, tuplet.y}, {tuplet.right, tuplet.y - HookLength});
    }
    dc.restore();

    auto x = middle - numberWidth / 2;
    for (auto *digit : digits) {
        dc.fillGlyphAt(*digit, {x - digit->bBox.SW.x, tuplet.y - numberHeight / 2 - digit->bBox.SW.y});
        x += digit->bBox.width();
    }
}

void SystemLayout::drawSlur(DrawContext &dc, const Curve &slur) const
{
    // A longer slur bows deeper, within limits that keep short slurs visible and long ones flat.
    constexpr float SlurDepthPerWidth = 0.1;
    constexpr float MinSlurDepth = 0.6;
    constexpr float MaxSlurDepth = 1.5;
    auto depth = std::clamp((slur.end.x - slur.start.x) * SlurDepthPerWidth, MinSlurDepth, MaxSlurDepth);
    drawCurve(dc, slur, depth, ctx->slurEndpointThickness(), ctx->slurMidpointThickness());
}

float ColumnsLayout::naturalWidth() const
{
    return width() - (springFactor - 1) * springLength();
}

float ColumnsLayout::springLength() const
{
    if (alignments.empty()) {
        return 0;
    }

    float length = 0;
    for (auto &[_, alignment] : alignments) {
        length += alignment->spring.left + alignment->spring.right;
    }
    // The space after the last column is not part of the width.
    return length - alignments.rbegin()->second->spring.right;
}

void ColumnsLayout::placeColumns(float factor)
{
    springFactor = factor;

    std::map<AlignmentKey, float> moves;
    float x = 0;
    for (auto &[key, alignment] : alignments) {
        auto newX = x + alignment->margin.left + alignment->spring.left * factor;
        moves[key] = newX - alignment->x;
        alignment->x = newX;
        x = alignment->x + alignment->width + alignment->margin.right + alignment->spring.right * factor;
    }

    auto fit = [](Layout &layout, float width) {
        auto minYs = layout.children | std::views::transform([](auto &l) { return l->position.y + l->bBox.SW.y; });
        auto maxYs = layout.children | std::views::transform([](auto &l) { return l->position.y + l->bBox.NE.y; });
        layout.bBox = {{0, std::ranges::min(minYs)}, {width, std::ranges::max(maxYs)}};
    };

    for (auto &staff : children) {
        for (auto &element : staff->children) {
            element->bBox += Point(moves.at(element->alignment->key()), 0);
        }
        fit(*staff, width());
    }
    fit(*this, width());
}

std::string MeasureLayout::name() const
{
    return "MeasureLayout";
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

void StaffLayout::draw(DrawContext &dc) const
{
    dc.save();

    dc.setStrokeWidth(ctx->staffLineThickness());

    for (float y : {-1, 0, 1, 2, 3}) {
        dc.strokeLine({0, y}, {bBox.width(), y});
    }

    dc.restore();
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
    place(countDigits, 2);
    place(unitDigits, 0);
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
    bBox = {{0, -1}, {ctx->thicknessForBarlineType(barline->barline), 3}};
}

void BarlineLayout::draw(DrawContext &dc) const
{
    dc.save();

    auto thickness = ctx->thicknessForBarlineType(barline->barline);
    auto x = thickness / 2;
    auto capExtra = ctx->staffLineThickness() / 2;

    dc.setStrokeWidth(thickness);
    dc.strokeLine({x, -1 - capExtra}, {x, 3 + capExtra});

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

void ClefEventLayout::measure()
{
    bBox = glyph.bBox + Point(0, ctx->yForStaffPosition(staffPosition));
}

void ClefEventLayout::draw(DrawContext &dc) const
{
    dc.fillGlyphAt(glyph, {0, 0});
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

std::string NoteEventLayout::name() const
{
    return "NoteEventLayout";
}

ID NoteEventLayout::modelID() const
{
    return noteEvent->id;
}

AlignmentKey NoteEventLayout::alignmentKey() const
{
    return {time, AlignmentType::NoteEvent};
}

Margin NoteEventLayout::margin() const
{
    return marginOfVoiceEvent(time);
}

Spring NoteEventLayout::spring() const
{
    return springOfVoiceEvent(duration);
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

void NoteEventLayout::measure()
{
    placeAccidentals();

    bBox = {};
    for (auto &child : children) {
        auto &note = child->as<NoteLayout>();
        note.measure();
        bBox |= note.bBox;
    }
}

void NoteEventLayout::draw(DrawContext &dc) const
{
}

// Stems are always up for now, so the highest notehead carries the top.
float NoteEventLayout::top() const
{
    auto highest = std::ranges::max(children | std::views::transform([](auto &child) { return child->template as<NoteLayout>().staffPosition; }));
    auto hasStem = duration.base < NoteValueBase::whole;
    return std::max(bBox.NE.y, ctx->yForStaffPosition(highest) + (hasStem ? StemLength : 0));
}

// Stems are always up for now, so a slur goes below the lowest notehead.
// TODO: Put the slur above when the stems are down.
Point NoteEventLayout::slurPoint() const
{
    constexpr float Gap = 0.25;

    auto lowest = std::ranges::min(children, {}, [](auto &child) { return child->template as<NoteLayout>().staffPosition; });
    auto &note = lowest->as<NoteLayout>();
    auto &box = note.glyph.bBox;
    return origin() + note.origin() + Point(box.SW.x + box.width() / 2, box.SW.y - Gap);
}

std::string RestLayout::name() const
{
    return "RestLayout";
}

ID RestLayout::modelID() const
{
    return id;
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

Spring RestLayout::spring() const
{
    return springOfVoiceEvent(duration);
}

// The origins of the SMuFL rest glyphs are on the line that the rest is written on:
// the whole rest hangs from the fourth line, and the others stand on or around the middle line.
float RestLayout::y() const
{
    return ctx->yForStaffPosition(duration.base == NoteValueBase::whole ? 2 : 0);
}

void RestLayout::measure()
{
    bBox = glyph.bBox + Point(0, y());
    bBox.NE.x += dotsWidth(*ctx, duration.dots);
}

void RestLayout::draw(DrawContext &dc) const
{
    dc.fillGlyphAt(glyph, {0, 0});

    // The dots of every rest are in the space above the middle line.
    constexpr float DotsY = 1.5;
    drawDots(dc, *ctx, glyph.bBox.NE.x, DotsY - y(), duration.dots);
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
    // TODO: Include the stem and the flag, so that a flag does not run into the next note.
    // Revisit with beams and stem directions, which change where flags go and how much space they need.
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

    // PROVISIONAL: Stem is always up with a fixed length of StemLength staff spaces.
    // Should follow stem direction, beams and SMuFL engraving defaults.
    std::optional<Point> stemUpSE;
    switch (duration().base) {
    case NoteValueBase::half:
        stemUpSE = ctx->font->glyphsWithAnchors.noteheadHalf.stemUpSE;
        break;
    case NoteValueBase::quarter:
    case NoteValueBase::eighth:
    case NoteValueBase::_16th:
    case NoteValueBase::_32nd:
    case NoteValueBase::_64th:
    case NoteValueBase::_128th:
        stemUpSE = ctx->font->glyphsWithAnchors.noteheadBlack.stemUpSE;
        break;
    default:
        break;
    }

    if (stemUpSE) {
        float stemX = stemUpSE->x - ctx->stemThickness() / 2;
        float bottom = stemUpSE->y;
        float top = bottom + StemLength;

        // SMuFL: flags are registered so that "y=0 represents the end of a stem drawn at its normal length",
        // and the y of stemUpNW is "the amount by which an up-stem should be lengthened from its nominal unmodified length
        // in order to ensure a good connection with a flag". The x of the anchor is the left edge of the stem.
        // https://smufl.formats.music/latest/specification/glyphswithanchors.html
        auto flag = ctx->flagUpFor(duration().base);
        float stemEnd = flag ? top + flag->stemUpNW.y : top;

        dc.setStrokeWidth(ctx->stemThickness());
        dc.strokeLine({stemX, stemEnd}, {stemX, bottom});

        if (flag) {
            float stemLeft = stemX - ctx->stemThickness() / 2;
            dc.fillGlyphAt(ctx->font->glyphs.at(flag->glyph), {stemLeft - flag->stemUpNW.x, top});
        }
    }

    dc.restore();
}

// The origin is on the staff position of the note. An accidental can reach below the notehead.
float NoteLayout::baseline() const
{
    return ctx->yForStaffPosition(staffPosition) - bBox.SW.y;
}

// TODO: Curve the upper notes of a chord upward, and follow the stem direction when it is not always up.
constexpr float TieNoteGap = 0.15;
constexpr float TieBelow = -0.4;

Point NoteLayout::tieStart() const
{
    return {glyph.bBox.NE.x + dotsWidth(*ctx, duration().dots) + TieNoteGap, TieBelow};
}

Point NoteLayout::tieEnd() const
{
    return {glyph.bBox.SW.x - TieNoteGap, TieBelow};
}

const NoteValue &NoteLayout::duration() const
{
    return parent.lock()->as<NoteEventLayout>().duration;
}
