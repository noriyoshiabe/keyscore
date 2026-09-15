#include "ObjectView.h"
#include "Document.h"

#include <limits>

std::string StaffView::name() const
{
    return "StaffView";
}

void StaffView::measure()
{
    View::measure();

    rect.size.width = std::ranges::fold_left(children | std::views::transform([](const auto &child) {
        return child->rect.size.width;
    }), 0.0f, std::plus<float>());

    // XXX: tempolrary

    rect.size.height = std::ranges::max(children | std::views::transform([](const auto &child) { 
        return child->rect.size.height; 
    }));
    rect.origin.y = std::ranges::min(children | std::views::transform([](const auto &child) { 
        return child->rect.origin.y; 
    }));
    offset.y = std::ranges::min(children | std::views::transform([](const auto &child) { 
        auto objectView = static_cast<ObjectView *>(child.get());
        return objectView->offset.y; 
    }));
}

std::string ClefEventView::name() const
{
    return "ClefEventView";
}

void ClefEventView::measure()
{
    auto findGlyph = [&](ClefSign clefSign) -> const Glyph & {
        static const std::unordered_map<ClefSign, GlyphID> conversion = {
            {ClefSign::G, GlyphID::gClef},
        };
        return vc->font->glyphs.at(conversion.at(clefSign));
    };

    auto glyph = findGlyph(ref->sign);

    rect.size.width = glyph.bBox.NE.x - glyph.bBox.SW.x;
    rect.size.height = glyph.bBox.NE.y - glyph.bBox.SW.y;

    rect.origin.y = ref->staffPosition * 0.5 + 1;
    rect.origin.y += offset.y = glyph.bBox.SW.y;
}

std::string TimeSignatureView::name() const
{
    return "TimeSignatureView";
}

void TimeSignatureView::measure()
{
    auto findGlyph = [&](int16_t number) -> const Glyph & {
        static const std::unordered_map<int16_t, GlyphID> conversion = {
            {4, GlyphID::timeSig4},
        };
        return vc->font->glyphs.at(conversion.at(number));
    };

    auto glyphCount = findGlyph(ref->count);
    auto glyphUnit = findGlyph(ref->unit);

    rect.size.width = std::max(rect.size.width, glyphCount.bBox.NE.x - glyphCount.bBox.SW.x);
    rect.size.width = std::max(rect.size.width, glyphUnit.bBox.NE.x - glyphUnit.bBox.SW.x);

    rect.size.height = glyphCount.bBox.NE.y - glyphUnit.bBox.SW.y;

    rect.origin.y = 0;
    rect.origin.y += offset.y = glyphUnit.bBox.SW.y;
}

std::string MeasureView::name() const
{
    return "MeasureView";
}

void MeasureView::measure()
{
    View::measure();

    rect.size.width = std::ranges::fold_left(children | std::views::transform([](const auto &child) {
        return child->rect.size.width;
    }), 0.0f, std::plus<float>());

    // XXX: tempolrary

    rect.size.height = std::ranges::max(children | std::views::transform([](const auto &child) { 
        return child->rect.size.height; 
    }));
    rect.origin.y = std::ranges::min(children | std::views::transform([](const auto &child) { 
        return child->rect.origin.y; 
    }));
    offset.y = std::ranges::min(children | std::views::transform([](const auto &child) { 
        auto objectView = static_cast<ObjectView *>(child.get());
        return objectView->offset.y; 
    }));
}

std::string NoteEventView::name() const
{
    return "NoteEventView";
}

void NoteEventView::measure()
{
    auto findGlyph = [&](NoteValueBase base) -> const Glyph & {
        static const std::unordered_map<NoteValueBase, GlyphID> conversion = {
            {NoteValueBase::whole, GlyphID::noteheadWhole},
        };
        return vc->font->glyphs.at(conversion.at(base));
    };

    auto calcPitchY = [&](Pitch pitch) -> float {
        static const std::unordered_map<NoteStep, float> conversion = {
            {NoteStep::C, -2},
        };
        return conversion.at(pitch.step) + pitch.alter * 0.5 + (pitch.octave - 4) * 3.5;
    };

    auto glyph = findGlyph(ref->duration.base);

    rect.size.width = glyph.bBox.NE.x - glyph.bBox.SW.x;

    float minY = std::numeric_limits<float>::max();
    float maxY = -std::numeric_limits<float>::max();

    for (auto &note : ref->notes) {
        float y = calcPitchY(note->pitch);
        minY = std::min(minY, y);
        maxY = std::min(minY, y);
    }

    rect.size.height = (maxY + glyph.bBox.NE.y) - (minY + glyph.bBox.SW.y);

    rect.origin.y = 0;
    rect.origin.y += offset.y = minY + glyph.bBox.SW.y;
}
