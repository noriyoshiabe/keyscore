#include "LayoutContext.h"

#include "Document.h"
#include "MusicFont.h"
#include "Util.h"

#include <cstdint>
#include <format>

GlyphID LayoutContext::glyphIDFor(ClefSign clefSign)
{
    switch (clefSign) {
    case ClefSign::G:
        return GlyphID::gClef;
    default:
        throw util::runtime_error("Unimplemented GlyphID for clefSign={}", clefSign);
    }
}

GlyphID LayoutContext::glyphIDFor(NoteValueBase noteValueBase)
{
    switch (noteValueBase) {
    case NoteValueBase::whole:
        return GlyphID::noteheadWhole;
    case NoteValueBase::half:
        return GlyphID::noteheadHalf;
    case NoteValueBase::quarter:
        return GlyphID::noteheadBlack;
    case NoteValueBase::eighth:
        return GlyphID::noteheadBlack;
    default:
        throw util::runtime_error("Unimplemented GlyphID for noteValueBase={}", noteValueBase);
    }
}

GlyphID LayoutContext::glyphIDForTimeSigN(int16_t number)
{
    switch (number) {
    case 4:
        return GlyphID::timeSig4;
    default:
        throw util::runtime_error("Unimplemented GlyphID for number={}", number);
    }
}

const Glyph &LayoutContext::glyphFor(ClefSign clefSign)
{
    return font->glyphs.at(glyphIDFor(clefSign));
}

const Glyph &LayoutContext::glyphFor(NoteValueBase noteValueBase)
{
    return font->glyphs.at(glyphIDFor(noteValueBase));
}

const Glyph &LayoutContext::glyphForTimeSigN(int16_t number)
{
    return font->glyphs.at(glyphIDForTimeSigN(number));
}

float LayoutContext::yForPitch(const Pitch &pitch)
{
    auto yOffsetForNoteStep = [](NoteStep noteStep) {
        switch (noteStep) {
        case NoteStep::C:
            return -2.0;
        case NoteStep::D:
            return -1.5;
        case NoteStep::E:
            return -1.0;
        case NoteStep::F:
            return -0.5;
        case NoteStep::G:
            return -0.0;
        case NoteStep::A:
            return 0.5;
        case NoteStep::B:
            return 1.0;
        default:
            throw util::runtime_error("Unimplemented yOffset for noteStep={}", noteStep);
        }
    };

    return yOffsetForNoteStep(pitch.step) + pitch.alter * 0.5 + (pitch.octave - 4) * 3.5;
}

float LayoutContext::thicknessForBarlineType(BarlineType barlineType)
{
    switch (barlineType) {
    case BarlineType::regular:
        return font->engravingDefaults.thinBarlineThickness;
    default:
        return 0;
    }
}

float LayoutContext::staffLineThickness()
{
    return font->engravingDefaults.staffLineThickness;
}

float LayoutContext::legerLineExtension()
{
    return font->engravingDefaults.legerLineExtension;
}

float LayoutContext::legerLineThickness()
{
    return font->engravingDefaults.legerLineThickness;
}

float LayoutContext::stemThickness()
{
    return font->engravingDefaults.stemThickness;
}
