#include "LayoutContext.h"

#include "Document.h"
#include "MusicFont.h"
#include "Util.h"

#include <cstdint>
#include <format>

GlyphID LayoutContext::glyphIDFor(ClefSign clefSign)
{
    switch (clefSign) {
    case ClefSign::C:
        return GlyphID::cClef;
    case ClefSign::F:
        return GlyphID::fClef;
    case ClefSign::G:
        return GlyphID::gClef;
    }
    throw util::runtime_error("Unimplemented GlyphID for clefSign={}", clefSign);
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

GlyphID LayoutContext::glyphIDForRest(NoteValueBase noteValueBase)
{
    switch (noteValueBase) {
    case NoteValueBase::whole:
        return GlyphID::restWhole;
    case NoteValueBase::half:
        return GlyphID::restHalf;
    case NoteValueBase::quarter:
        return GlyphID::restQuarter;
    case NoteValueBase::eighth:
        return GlyphID::rest8th;
    case NoteValueBase::_16th:
        return GlyphID::rest16th;
    case NoteValueBase::_32nd:
        return GlyphID::rest32nd;
    case NoteValueBase::_64th:
        return GlyphID::rest64th;
    case NoteValueBase::_128th:
        return GlyphID::rest128th;
    default:
        throw util::runtime_error("Unimplemented rest GlyphID for noteValueBase={}", noteValueBase);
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

const Glyph &LayoutContext::glyphForRest(NoteValueBase noteValueBase)
{
    return font->glyphs.at(glyphIDForRest(noteValueBase));
}

const Glyph &LayoutContext::glyphForKeySignature(int fifths)
{
    return font->glyphs.at(0 < fifths ? GlyphID::accidentalSharp : GlyphID::accidentalFlat);
}

float LayoutContext::yForStaffPosition(int staffPosition)
{
    // The staff lines are at y = -1 to 3, so the middle line, staff position 0, is at y = 1.
    return staffPosition * 0.5 + 1;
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

float LayoutContext::tieEndpointThickness()
{
    return font->engravingDefaults.tieEndpointThickness;
}

float LayoutContext::tieMidpointThickness()
{
    return font->engravingDefaults.tieMidpointThickness;
}
