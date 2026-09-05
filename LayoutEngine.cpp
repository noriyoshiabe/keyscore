#include "LayoutEngine.h"
#include "MusicFont.h"
#include <memory>

std::unique_ptr<Geometry> LayoutEngine::layout(Document &document, MusicFont &font)
{
    // TODO: build from document

    StaffGeometry staff;

    staff.elements.push_back(LineElement{{0, -1}, {50, -1}, font.engravingDefaults.staffLineThickness});
    staff.elements.push_back(LineElement{{0,  0}, {50,  0}, font.engravingDefaults.staffLineThickness});
    staff.elements.push_back(LineElement{{0,  1}, {50,  1}, font.engravingDefaults.staffLineThickness});
    staff.elements.push_back(LineElement{{0,  2}, {50,  2}, font.engravingDefaults.staffLineThickness});
    staff.elements.push_back(LineElement{{0,  3}, {50,  3}, font.engravingDefaults.staffLineThickness});

    float currentX = 0;
    Glyph g;

    currentX += 0.5;

    g = font.glyphs[GlyphID::gClef];
    staff.elements.push_back(GlyphElement{{currentX, -2 * 0.5 + 1}, g.id});

    currentX += g.advanceWidth;
    currentX += 0.5;

    g = font.glyphs[GlyphID::timeSig4];
    staff.elements.push_back(GlyphElement{{currentX, 0}, g.id});
    staff.elements.push_back(GlyphElement{{currentX, 2}, g.id});

    currentX += g.advanceWidth;
    currentX += 1.2;

    g = font.glyphs[GlyphID::noteheadWhole];
    staff.elements.push_back(GlyphElement{{currentX, -2}, g.id});

    float ledgerLineLeft = g.bBox.SW.x - font.engravingDefaults.legerLineExtension;
    float ledgerLineRight = g.bBox.NE.x + font.engravingDefaults.legerLineExtension;
    staff.elements.push_back(LineElement{{currentX + ledgerLineLeft,  -2}, {currentX + ledgerLineRight,  -2}, font.engravingDefaults.legerLineThickness});

    currentX += g.advanceWidth;
    currentX += std::pow(4, 0.6) * 2;

    staff.elements.push_back(LineElement{{0,  -1}, {0,  3}, font.engravingDefaults.thinBarlineThickness});

    RootGeometry root;
    root.children.push_back(std::make_unique<StaffGeometry>(std::move(staff)));

    return std::make_unique<RootGeometry>(std::move(root));
}
