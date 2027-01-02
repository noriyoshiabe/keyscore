#include "LayoutContext.h"

#include "Document.h"
#include "MusicFont.h"
#include "Util.h"

#include <format>
#include <optional>
#include <string>
#include <utility>
#include <vector>

GlyphID LayoutContext::glyphIDFor(ClefSign clefSign)
{
    switch (clefSign) {
    case ClefSign::C:
        return GlyphID::cClef;
    case ClefSign::F:
        return GlyphID::fClef;
    case ClefSign::G:
        return GlyphID::gClef;
    case ClefSign::P:
        return GlyphID::unpitchedPercussionClef1;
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
    case NoteValueBase::eighth:
    case NoteValueBase::_16th:
    case NoteValueBase::_32nd:
    case NoteValueBase::_64th:
    case NoteValueBase::_128th:
        return GlyphID::noteheadBlack;
    case NoteValueBase::breve:
        return GlyphID::noteheadDoubleWhole;
    // TODO: Draw the longa, maxima and duplex maxima with their own noteheads and stems.
    case NoteValueBase::longa:
    case NoteValueBase::maxima:
    case NoteValueBase::duplexMaxima:
        return GlyphID::noteheadDoubleWhole;
    }
    throw util::runtime_error("Unknown noteValueBase={}", noteValueBase);
}

std::optional<LayoutContext::Flag> LayoutContext::flagFor(NoteValueBase noteValueBase, bool stemUp)
{
    auto &anchors = font->glyphsWithAnchors;
    switch (noteValueBase) {
    case NoteValueBase::eighth:
        return stemUp ? Flag{GlyphID::flag8thUp, anchors.flag8thUp.stemUpNW} : Flag{GlyphID::flag8thDown, anchors.flag8thDown.stemDownSW};
    case NoteValueBase::_16th:
        return stemUp ? Flag{GlyphID::flag16thUp, anchors.flag16thUp.stemUpNW} : Flag{GlyphID::flag16thDown, anchors.flag16thDown.stemDownSW};
    case NoteValueBase::_32nd:
        return stemUp ? Flag{GlyphID::flag32ndUp, anchors.flag32ndUp.stemUpNW} : Flag{GlyphID::flag32ndDown, anchors.flag32ndDown.stemDownSW};
    case NoteValueBase::_64th:
        return stemUp ? Flag{GlyphID::flag64thUp, anchors.flag64thUp.stemUpNW} : Flag{GlyphID::flag64thDown, anchors.flag64thDown.stemDownSW};
    case NoteValueBase::_128th:
        return stemUp ? Flag{GlyphID::flag128thUp, anchors.flag128thUp.stemUpNW} : Flag{GlyphID::flag128thDown, anchors.flag128thDown.stemDownSW};
    default:
        return std::nullopt;
    }
}

GlyphID LayoutContext::glyphIDForTimeSigDigit(int digit)
{
    if (digit < 0 || 9 < digit) {
        throw util::runtime_error("Not a digit of a time signature: {}", digit);
    }
    // SMuFL puts timeSig0 to timeSig9 at U+E080 to U+E089, in order.
    return static_cast<GlyphID>(static_cast<char32_t>(GlyphID::timeSig0) + digit);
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

std::vector<const Glyph *> LayoutContext::glyphsForTimeSigNumber(int number)
{
    std::vector<const Glyph *> glyphs;
    for (auto digit : std::to_string(number)) {
        glyphs.push_back(&font->glyphs.at(glyphIDForTimeSigDigit(digit - '0')));
    }
    return glyphs;
}

std::vector<const Glyph *> LayoutContext::glyphsForTupletNumber(int number)
{
    // SMuFL puts tuplet0 to tuplet9 at U+E880 to U+E889, in order.
    std::vector<const Glyph *> glyphs;
    for (auto digit : std::to_string(number)) {
        glyphs.push_back(&font->glyphs.at(static_cast<GlyphID>(static_cast<char32_t>(GlyphID::tuplet0) + (digit - '0'))));
    }
    return glyphs;
}

// The fingering digits of SMuFL stand for the digits of a text font, which Keyscore does not have yet.
// They are upright and about one staff space high, which fits between the lines of a tab staff.
std::vector<const Glyph *> LayoutContext::glyphsForFret(int fret)
{
    static constexpr GlyphID Digits[] = {GlyphID::fingering0, GlyphID::fingering1, GlyphID::fingering2, GlyphID::fingering3, GlyphID::fingering4,
                                         GlyphID::fingering5, GlyphID::fingering6, GlyphID::fingering7, GlyphID::fingering8, GlyphID::fingering9};
    std::vector<const Glyph *> glyphs;
    for (auto digit : std::to_string(fret)) {
        glyphs.push_back(&font->glyphs.at(Digits[digit - '0']));
    }
    return glyphs;
}

// SMuFL has tab clefs for four and six lines only.
// The clef for six lines fits a staff of five as well, because it is as high as four spaces of a tab staff.
const Glyph &LayoutContext::glyphForTabClef(int stringCount)
{
    return font->glyphs.at(stringCount <= 4 ? GlyphID::fourStringTabClefSerif : GlyphID::sixStringTabClefSerif);
}

const Glyph &LayoutContext::glyphForRest(NoteValueBase noteValueBase)
{
    return font->glyphs.at(glyphIDForRest(noteValueBase));
}

const Glyph &LayoutContext::glyphForKeySignature(int fifths)
{
    return font->glyphs.at(0 < fifths ? GlyphID::accidentalSharp : GlyphID::accidentalFlat);
}

const Glyph *LayoutContext::glyphForAccidental(int alter)
{
    switch (alter) {
    case -2:
        return &font->glyphs.at(GlyphID::accidentalDoubleFlat);
    case -1:
        return &font->glyphs.at(GlyphID::accidentalFlat);
    case 0:
        return &font->glyphs.at(GlyphID::accidentalNatural);
    case 1:
        return &font->glyphs.at(GlyphID::accidentalSharp);
    case 2:
        return &font->glyphs.at(GlyphID::accidentalDoubleSharp);
    default:
        return nullptr;
    }
}

float LayoutContext::yForStaffPosition(int staffPosition)
{
    // The staff lines are at y = -1 to 3, so the middle line, staff position 0, is at y = 1.
    return staffPosition * 0.5 + 1;
}

float LayoutContext::yForString(int string)
{
    // The top line is at y = 3, as on a five-line staff.
    // The lines are 1.5 staff spaces apart, which leaves room for a fret between them, and fits the tab clefs of SMuFL.
    constexpr float TabLineDistance = 1.5;
    return 3 - TabLineDistance * static_cast<float>(string - 1);
}

// The separations of SMuFL are from the right edge of a line to the left edge of the next.
// See https://w3c.github.io/smufl/latest/specification/engravingdefaults.html.
std::vector<std::pair<float, float>> LayoutContext::barlineLines(BarlineType barlineType)
{
    auto &defaults = font->engravingDefaults;
    auto thin = defaults.thinBarlineThickness;
    switch (barlineType) {
    case BarlineType::_double:
        return {{0, thin}, {thin + defaults.barlineSeparation, thin}};
    case BarlineType::final:
        return {{0, thin}, {thin + defaults.thinThickBarlineSeparation, defaults.thickBarlineThickness}};
    // TODO: Draw the other types, such as dashed and dotted, which only come from MNX files.
    default:
        return {{0, thin}};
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

float LayoutContext::beamThickness()
{
    return font->engravingDefaults.beamThickness;
}

float LayoutContext::beamSpacing()
{
    return font->engravingDefaults.beamSpacing;
}

float LayoutContext::tieEndpointThickness()
{
    return font->engravingDefaults.tieEndpointThickness;
}

float LayoutContext::tieMidpointThickness()
{
    return font->engravingDefaults.tieMidpointThickness;
}

float LayoutContext::slurEndpointThickness()
{
    return font->engravingDefaults.slurEndpointThickness;
}

float LayoutContext::slurMidpointThickness()
{
    return font->engravingDefaults.slurMidpointThickness;
}

float LayoutContext::tupletBracketThickness()
{
    return font->engravingDefaults.tupletBracketThickness;
}

float LayoutContext::bracketThickness()
{
    return font->engravingDefaults.bracketThickness;
}

float LayoutContext::thinBarlineThickness()
{
    return font->engravingDefaults.thinBarlineThickness;
}
