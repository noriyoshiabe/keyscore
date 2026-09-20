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
    timeSig4 = 0xE084,
    noteheadWhole = 0xE0A2,
};

struct GlyphName {
    GlyphID id;
    std::string name;
};

#define Entry(id) { GlyphID::id, #id }

inline const GlyphName GlyphNames[] = {
    Entry(gClef),
    Entry(timeSig4),
    Entry(noteheadWhole),
};

#undef Entry

struct MoveTo  { Point to; };
struct LineTo  { Point to; };
struct ConicTo { Point control; Point to; };
struct CubicTo { Point control1; Point control2; Point to; };

using PathCommand = std::variant<MoveTo, LineTo, ConicTo, CubicTo>;
using Path = std::vector<PathCommand>;

struct BBox {
    Point NE;
    Point SW;

    constexpr float width() const noexcept { return NE.x - SW.x; }
    constexpr float height() const noexcept { return NE.y - SW.y; }
    constexpr Size size() const noexcept { return { width(), height() }; }
    constexpr Rect rect() const noexcept { return { { SW.x, SW.y }, size(), }; }
};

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
};

struct MusicFont {
    EngravingDefaults engravingDefaults;
    std::unordered_map<GlyphID, const Glyph> glyphs;

    static std::expected<MusicFont, std::string> load(const std::string &fontPath, const std::string &metadataPath);
};
