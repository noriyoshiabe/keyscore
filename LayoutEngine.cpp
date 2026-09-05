#include "LayoutEngine.h"
#include "Geometry.h"
#include "MusicFont.h"

std::unique_ptr<Geometry> LayoutEngine::layout(Document &document, MusicFont &font)
{
    // TODO: build from document

    auto box = std::make_unique<BoxGeometry>(Point{5, -7});

    box->children.push_back(std::make_unique<LineGeometry>(Point{0, -1}, Point{50, -1}, font.engravingDefaults.staffLineThickness));
    box->children.push_back(std::make_unique<LineGeometry>(Point{0,  0}, Point{50,  0}, font.engravingDefaults.staffLineThickness));
    box->children.push_back(std::make_unique<LineGeometry>(Point{0,  1}, Point{50,  1}, font.engravingDefaults.staffLineThickness));
    box->children.push_back(std::make_unique<LineGeometry>(Point{0,  2}, Point{50,  2}, font.engravingDefaults.staffLineThickness));
    box->children.push_back(std::make_unique<LineGeometry>(Point{0,  3}, Point{50,  3}, font.engravingDefaults.staffLineThickness));

    float currentX = 0;
    Glyph g;

    currentX += 0.5;

    g = font.glyphs[GlyphID::gClef];
    box->children.push_back(std::make_unique<GlyphGeometry>(Point{currentX, -2 * 0.5 + 1}, g.id));

    currentX += g.advanceWidth;
    currentX += 0.5;

    g = font.glyphs[GlyphID::timeSig4];
    box->children.push_back(std::make_unique<GlyphGeometry>(Point{currentX, 0}, g.id));
    box->children.push_back(std::make_unique<GlyphGeometry>(Point{currentX, 2}, g.id));

    currentX += g.advanceWidth;
    currentX += 1.2;

    g = font.glyphs[GlyphID::noteheadWhole];
    box->children.push_back(std::make_unique<GlyphGeometry>(Point{currentX, -2}, g.id));

    float ledgerLineLeft = g.bBox.SW.x - font.engravingDefaults.legerLineExtension;
    float ledgerLineRight = g.bBox.NE.x + font.engravingDefaults.legerLineExtension;
    box->children.push_back(std::make_unique<LineGeometry>(Point{currentX + ledgerLineLeft,  -2}, Point{currentX + ledgerLineRight,  -2}, font.engravingDefaults.legerLineThickness));

    currentX += g.advanceWidth;
    currentX += std::pow(4, 0.6) * 2;

    box->children.push_back(std::make_unique<LineGeometry>(Point{0,  -1}, Point{0, 3}, font.engravingDefaults.thinBarlineThickness));

    return box;
}
