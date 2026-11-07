#pragma once

#include "Document.h"
#include "MusicFont.h"

#include <memory>
#include <vector>

class LayoutContext {
public:
    std::shared_ptr<const Document> document;
    std::shared_ptr<const MusicFont> font;

    GlyphID glyphIDFor(ClefSign clefSign);
    GlyphID glyphIDFor(NoteValueBase noteValueBase);
    GlyphID glyphIDForTimeSigDigit(int digit);
    GlyphID glyphIDForRest(NoteValueBase noteValueBase);

    const Glyph &glyphFor(ClefSign clefSign);
    const Glyph &glyphFor(NoteValueBase noteValueBase);
    // The digits of `number`, from left to right.
    std::vector<const Glyph *> glyphsForTimeSigNumber(int number);
    const Glyph &glyphForRest(NoteValueBase noteValueBase);
    // The sharp for a positive `fifths`, and the flat otherwise.
    const Glyph &glyphForKeySignature(int fifths);

    float yForStaffPosition(int staffPosition);
    float thicknessForBarlineType(BarlineType barlineType);
    float staffLineThickness();
    float legerLineExtension();
    float legerLineThickness();
    float stemThickness();
    float tieEndpointThickness();
    float tieMidpointThickness();
};
