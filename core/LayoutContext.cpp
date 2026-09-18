#include "LayoutContext.h"
#include "Document.h"
#include "MusicFont.h"

GlyphID LayoutContext::glyphIDFor(ClefSign clefSign)
{
    switch (clefSign) {
    case ClefSign::G:
        return GlyphID::gClef;
    default:
        throw std::runtime_error(std::format("Unimplemented GlyphID for clefSign={}", clefSign));
    }
}

GlyphID LayoutContext::glyphIDFor(NoteValueBase noteValueBase)
{
    switch (noteValueBase) {
    case NoteValueBase::whole:
        return GlyphID::noteheadWhole;
    default:
        throw std::runtime_error(std::format("Unimplemented GlyphID for noteValueBase={}", noteValueBase));
    }
}

GlyphID LayoutContext::glyphIDForTimeSigN(int16_t number)
{
    switch (number) {
    case 4:
        return GlyphID::timeSig4;
    default:
        throw std::runtime_error(std::format("Unimplemented GlyphID for number={}", number));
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
