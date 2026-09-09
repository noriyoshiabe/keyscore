#include "ScrollLayoutStrategy.h"
#include "Document.h"
#include "MusicFont.h"
#include "Blackboard.h"

static std::unique_ptr<Geometry> mockGeometry(MusicFont &font);

std::unique_ptr<Geometry> ScrollLayoutStrategy::layout(Document &document, MusicFont &font)
{
    blackboard = Blackboard::build(document, font);
    
    return mockGeometry(font);
}

static std::unique_ptr<Geometry> mockGeometry(MusicFont &font)
{
    auto box = BoxGeometry{{5, -7}};

    box.children.push_back(LineGeometry{{0, -1}, {50, -1}, font.engravingDefaults.staffLineThickness});
    box.children.push_back(LineGeometry{{0,  0}, {50,  0}, font.engravingDefaults.staffLineThickness});
    box.children.push_back(LineGeometry{{0,  1}, {50,  1}, font.engravingDefaults.staffLineThickness});
    box.children.push_back(LineGeometry{{0,  2}, {50,  2}, font.engravingDefaults.staffLineThickness});
    box.children.push_back(LineGeometry{{0,  3}, {50,  3}, font.engravingDefaults.staffLineThickness});

    float currentX = 0;
    Glyph g;

    currentX += 0.5;

    g = font.glyphs[GlyphID::gClef];
    box.children.push_back(GlyphGeometry{{currentX, -2 * 0.5 + 1}, g.id});

    currentX += g.advanceWidth;
    currentX += 0.5;

    g = font.glyphs[GlyphID::timeSig4];
    box.children.push_back(GlyphGeometry{{currentX, 0}, g.id});
    box.children.push_back(GlyphGeometry{{currentX, 2}, g.id});

    currentX += g.advanceWidth;
    currentX += 1.2;

    g = font.glyphs[GlyphID::noteheadWhole];
    box.children.push_back(GlyphGeometry{{currentX, -2}, g.id});

    float ledgerLineLeft = g.bBox.SW.x - font.engravingDefaults.legerLineExtension;
    float ledgerLineRight = g.bBox.NE.x + font.engravingDefaults.legerLineExtension;
    box.children.push_back(LineGeometry{{currentX + ledgerLineLeft,  -2}, {currentX + ledgerLineRight,  -2}, font.engravingDefaults.legerLineThickness});

    currentX += g.advanceWidth;
    currentX += std::pow(4, 0.6) * 2;

    box.children.push_back(LineGeometry{{0,  -1}, Point{0, 3}, font.engravingDefaults.thinBarlineThickness});

    return std::make_unique<Geometry>(box);
}
