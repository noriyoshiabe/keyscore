#pragma once

#include "Document.h"
#include "MusicFont.h"
#include "TextFont.h"
#include "Type.h"

#include <memory>
#include <optional>
#include <utility>
#include <vector>

class LayoutContext {
public:
    struct Flag {
        GlyphID glyph;
        // Where the flag meets the stem: stemUpNW for a flag up, and stemDownSW for a flag down.
        Point stemAnchor;
    };

    std::shared_ptr<const Document> document;
    std::shared_ptr<const MusicFont> font;
    std::shared_ptr<const TextFont> textFont;

    GlyphID glyphIDFor(ClefSign clefSign);
    GlyphID glyphIDFor(NoteValueBase noteValueBase);
    GlyphID glyphIDForTimeSigDigit(int digit);
    GlyphID glyphIDForRest(NoteValueBase noteValueBase);
    // The flag of an up or a down stem, and none for a quarter note or longer.
    std::optional<Flag> flagFor(NoteValueBase noteValueBase, bool stemUp);

    const Glyph &glyphFor(ClefSign clefSign);
    const Glyph &glyphFor(NoteValueBase noteValueBase);
    // The digits of `number`, from left to right.
    std::vector<const Glyph *> glyphsForTimeSigNumber(int number);
    // The digits of `number`, from left to right.
    std::vector<const Glyph *> glyphsForTupletNumber(int number);
    // The digits of `fret`, from left to right.
    std::vector<const Glyph *> glyphsForFret(int fret);
    const Glyph &glyphForTabClef(int stringCount);
    const Glyph &glyphForRest(NoteValueBase noteValueBase);
    // The sharp for a positive `fifths`, and the flat otherwise.
    const Glyph &glyphForKeySignature(int fifths);
    // nullptr for an alter beyond a double sharp or a double flat.
    const Glyph *glyphForAccidental(int alter);

    float yForStaffPosition(int staffPosition);
    // The y of the line of `string` on a tab staff, from 1 for the top line.
    float yForString(int string);
    // The lines that draw a barline, from the left, as the x of the left edge of each and its thickness.
    std::vector<std::pair<float, float>> barlineLines(BarlineType barlineType);
    float staffLineThickness();
    float legerLineExtension();
    float legerLineThickness();
    float stemThickness();
    float beamThickness();
    // From the inner edge of a beam to the outer edge of the next.
    float beamSpacing();
    float tieEndpointThickness();
    float tieMidpointThickness();
    float slurEndpointThickness();
    float slurMidpointThickness();
    float tupletBracketThickness();
    float bracketThickness();
    float thinBarlineThickness();
};
