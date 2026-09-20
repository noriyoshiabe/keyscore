#include "RootView.h"

std::string RootView::name() const
{
    return "RootView";
}

void RootView::draw(DrawContext &dc)
{
    dc.translate(2, -7);

    dc.setStrokeWidth(font->engravingDefaults.staffLineThickness);

    dc.strokeLine(0, -1, 50, -1);
    dc.strokeLine(0, 0, 50, 0);
    dc.strokeLine(0, 1, 50, 1);
    dc.strokeLine(0, 2, 50, 2);
    dc.strokeLine(0, 3, 50, 3);

    float currentX = 0;
    Glyph glyph;

    currentX += 0.5;

    glyph = font->glyphs.at(GlyphID::gClef);
    dc.fillGlyphAt(glyph, currentX, -2 * 0.5 + 1);

    currentX += glyph.advanceWidth;
    currentX += 0.5;

    glyph = font->glyphs.at(GlyphID::timeSig4);
    dc.fillGlyphAt(glyph, currentX, 0);
    dc.fillGlyphAt(glyph, currentX, 2);

    currentX += glyph.advanceWidth;
    currentX += 1.2;

    glyph = font->glyphs.at(GlyphID::noteheadWhole);
    dc.fillGlyphAt(glyph, currentX, -2);

    float ledgerLineLeft = glyph.bBox.SW.x - font->engravingDefaults.legerLineExtension;
    float ledgerLineRight = glyph.bBox.NE.x + font->engravingDefaults.legerLineExtension;

    dc.setStrokeWidth(font->engravingDefaults.legerLineThickness);
    dc.strokeLine(currentX + ledgerLineLeft, -2, currentX + ledgerLineRight, -2);

    currentX += glyph.advanceWidth;
    currentX += std::pow(4, 0.6) * 2;

    dc.setStrokeWidth(font->engravingDefaults.thinBarlineThickness);
    dc.strokeLine(currentX, -1, currentX, 3);

    dc.translate(0, -7);

    View::draw(dc);
}
