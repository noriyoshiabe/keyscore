#pragma once

#include "Type.h"

#include <nlohmann/json.hpp>

#include <expected>
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

using json = nlohmann::json;

enum class GlyphID : char32_t {
    brace = 0xE000,
    bracketTop = 0xE003,
    bracketBottom = 0xE004,
    gClef = 0xE050,
    cClef = 0xE05C,
    fClef = 0xE062,
    unpitchedPercussionClef1 = 0xE069,
    // Optional glyphs of Bravura, which SMuFL leaves to each font in the private use area.
    // Their names, 6stringTabClefSerif and 4stringTabClefSerif, start with a digit, which a C++ name cannot.
    sixStringTabClefSerif = 0xF40B,
    fourStringTabClefSerif = 0xF40D,
    timeSig0 = 0xE080,
    timeSig1 = 0xE081,
    timeSig2 = 0xE082,
    timeSig3 = 0xE083,
    timeSig4 = 0xE084,
    timeSig5 = 0xE085,
    timeSig6 = 0xE086,
    timeSig7 = 0xE087,
    timeSig8 = 0xE088,
    timeSig9 = 0xE089,
    noteheadDoubleWhole = 0xE0A0,
    noteheadWhole = 0xE0A2,
    noteheadHalf = 0xE0A3,
    noteheadBlack = 0xE0A4,
    augmentationDot = 0xE1E7,
    accidentalFlat = 0xE260,
    accidentalNatural = 0xE261,
    accidentalSharp = 0xE262,
    accidentalDoubleSharp = 0xE263,
    accidentalDoubleFlat = 0xE264,
    flag8thUp = 0xE240,
    flag16thUp = 0xE242,
    flag32ndUp = 0xE244,
    flag64thUp = 0xE246,
    flag128thUp = 0xE248,
    flag8thDown = 0xE241,
    flag16thDown = 0xE243,
    flag32ndDown = 0xE245,
    flag64thDown = 0xE247,
    flag128thDown = 0xE249,
    restWhole = 0xE4E3,
    restHalf = 0xE4E4,
    restQuarter = 0xE4E5,
    rest8th = 0xE4E6,
    rest16th = 0xE4E7,
    rest32nd = 0xE4E8,
    rest64th = 0xE4E9,
    rest128th = 0xE4EA,
    tuplet0 = 0xE880,
    tuplet1 = 0xE881,
    tuplet2 = 0xE882,
    tuplet3 = 0xE883,
    tuplet4 = 0xE884,
    tuplet5 = 0xE885,
    tuplet6 = 0xE886,
    tuplet7 = 0xE887,
    tuplet8 = 0xE888,
    tuplet9 = 0xE889,
    // SMuFL puts fingering0 to fingering5 at U+ED10 to U+ED15, and fingering6 to fingering9 at U+ED24 to U+ED27.
    fingering0 = 0xED10,
    fingering1 = 0xED11,
    fingering2 = 0xED12,
    fingering3 = 0xED13,
    fingering4 = 0xED14,
    fingering5 = 0xED15,
    fingering6 = 0xED24,
    fingering7 = 0xED25,
    fingering8 = 0xED26,
    fingering9 = 0xED27,
};

struct GlyphName {
    GlyphID id;
    std::string name;
};

#define Entry(id) { GlyphID::id, #id }

inline const GlyphName GlyphNames[] = {
    Entry(brace),
    Entry(bracketTop),
    Entry(bracketBottom),
    Entry(gClef),
    Entry(cClef),
    Entry(fClef),
    Entry(unpitchedPercussionClef1),
    {GlyphID::sixStringTabClefSerif, "6stringTabClefSerif"},
    {GlyphID::fourStringTabClefSerif, "4stringTabClefSerif"},
    Entry(timeSig0),
    Entry(timeSig1),
    Entry(timeSig2),
    Entry(timeSig3),
    Entry(timeSig4),
    Entry(timeSig5),
    Entry(timeSig6),
    Entry(timeSig7),
    Entry(timeSig8),
    Entry(timeSig9),
    Entry(noteheadDoubleWhole),
    Entry(noteheadWhole),
    Entry(noteheadHalf),
    Entry(noteheadBlack),
    Entry(augmentationDot),
    Entry(accidentalFlat),
    Entry(accidentalNatural),
    Entry(accidentalSharp),
    Entry(accidentalDoubleSharp),
    Entry(accidentalDoubleFlat),
    Entry(flag8thUp),
    Entry(flag16thUp),
    Entry(flag32ndUp),
    Entry(flag64thUp),
    Entry(flag128thUp),
    Entry(flag8thDown),
    Entry(flag16thDown),
    Entry(flag32ndDown),
    Entry(flag64thDown),
    Entry(flag128thDown),
    Entry(restWhole),
    Entry(restHalf),
    Entry(restQuarter),
    Entry(rest8th),
    Entry(rest16th),
    Entry(rest32nd),
    Entry(rest64th),
    Entry(rest128th),
    Entry(tuplet0),
    Entry(tuplet1),
    Entry(tuplet2),
    Entry(tuplet3),
    Entry(tuplet4),
    Entry(tuplet5),
    Entry(tuplet6),
    Entry(tuplet7),
    Entry(tuplet8),
    Entry(tuplet9),
    Entry(fingering0),
    Entry(fingering1),
    Entry(fingering2),
    Entry(fingering3),
    Entry(fingering4),
    Entry(fingering5),
    Entry(fingering6),
    Entry(fingering7),
    Entry(fingering8),
    Entry(fingering9),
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
    double advanceWidth{};
    BBox bBox{};
};

struct EngravingDefaults {
    float staffLineThickness;
    float thinBarlineThickness;
    float thickBarlineThickness;
    float barlineSeparation;
    float thinThickBarlineSeparation;
    float legerLineThickness;
    float legerLineExtension;
    float stemThickness;
    float beamThickness;
    float beamSpacing;
    float tieEndpointThickness;
    float tieMidpointThickness;
    float slurEndpointThickness;
    float slurMidpointThickness;
    float tupletBracketThickness;
    float bracketThickness;
};

struct GlyphsWithAnchors {
    struct {
        Point stemUpSE;
        Point stemDownNW;
    } noteheadBlack;
    struct {
        Point stemUpSE;
        Point stemDownNW;
    } noteheadHalf;
    struct {
        Point stemUpNW;
    } flag8thUp;
    struct {
        Point stemUpNW;
    } flag16thUp;
    struct {
        Point stemUpNW;
    } flag32ndUp;
    struct {
        Point stemUpNW;
    } flag64thUp;
    struct {
        Point stemUpNW;
    } flag128thUp;
    struct {
        Point stemDownSW;
    } flag8thDown;
    struct {
        Point stemDownSW;
    } flag16thDown;
    struct {
        Point stemDownSW;
    } flag32ndDown;
    struct {
        Point stemDownSW;
    } flag64thDown;
    struct {
        Point stemDownSW;
    } flag128thDown;
};

struct MusicFont {
    EngravingDefaults engravingDefaults;
    GlyphsWithAnchors glyphsWithAnchors;
    std::unordered_map<GlyphID, const Glyph> glyphs;

    static std::expected<MusicFont, std::string> load(const std::filesystem::path &fontPath, const std::filesystem::path &metadataPath);
};
