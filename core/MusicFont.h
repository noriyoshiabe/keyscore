#pragma once

#include "Type.h"

#include <nlohmann/json.hpp>

#include <expected>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

using json = nlohmann::json;

enum class GlyphID : char32_t {
    gClef = 0xE050,
    cClef = 0xE05C,
    fClef = 0xE062,
    timeSig4 = 0xE084,
    noteheadWhole = 0xE0A2,
    noteheadHalf = 0xE0A3,
    noteheadBlack = 0xE0A4,
    augmentationDot = 0xE1E7,
    accidentalFlat = 0xE260,
    accidentalNatural = 0xE261,
    accidentalSharp = 0xE262,
    flag8thUp = 0xE240,
    restWhole = 0xE4E3,
    restHalf = 0xE4E4,
    restQuarter = 0xE4E5,
    rest8th = 0xE4E6,
    rest16th = 0xE4E7,
    rest32nd = 0xE4E8,
    rest64th = 0xE4E9,
    rest128th = 0xE4EA,
};

struct GlyphName {
    GlyphID id;
    std::string name;
};

#define Entry(id) { GlyphID::id, #id }

inline const GlyphName GlyphNames[] = {
    Entry(gClef),
    Entry(cClef),
    Entry(fClef),
    Entry(timeSig4),
    Entry(noteheadWhole),
    Entry(noteheadHalf),
    Entry(noteheadBlack),
    Entry(augmentationDot),
    Entry(accidentalFlat),
    Entry(accidentalNatural),
    Entry(accidentalSharp),
    Entry(flag8thUp),
    Entry(restWhole),
    Entry(restHalf),
    Entry(restQuarter),
    Entry(rest8th),
    Entry(rest16th),
    Entry(rest32nd),
    Entry(rest64th),
    Entry(rest128th),
};

#undef Entry

struct MoveTo {
    Point to;
};
struct LineTo {
    Point to;
};
struct ConicTo {
    Point control;
    Point to;
};
struct CubicTo {
    Point control1;
    Point control2;
    Point to;
};

using PathCommand = std::variant<MoveTo, LineTo, ConicTo, CubicTo>;
using Path = std::vector<PathCommand>;

struct Glyph {
    GlyphID id;
    std::string_view name;
    Path path;
    double advanceWidth;
    BBox bBox;
};

struct EngravingDefaults {
    float staffLineThickness;
    float thinBarlineThickness;
    float legerLineThickness;
    float legerLineExtension;
    float stemThickness;
    float tieEndpointThickness;
    float tieMidpointThickness;
};

struct GlyphsWithAnchors {
    struct {
        Point stemUpSE;
    } noteheadBlack;
    struct {
        Point stemUpSE;
    } noteheadHalf;
    struct {
        Point stemUpNW;
    } flag8thUp;
};

struct MusicFont {
    EngravingDefaults engravingDefaults;
    GlyphsWithAnchors glyphsWithAnchors;
    std::unordered_map<GlyphID, const Glyph> glyphs;

    static std::expected<MusicFont, std::string> load(const std::string &fontPath, const std::string &metadataPath);
};
