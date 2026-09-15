#pragma once

#include <variant>
#include <vector>
#include <array>
#include <string>
#include <expected>
#include <unordered_map>

#include <nlohmann/json.hpp>
using json = nlohmann::json;

#include "Type.h"

enum class GlyphID {
    gClef,
    timeSig4,
    noteheadWhole,

    Count,
};

struct GlyphName {
    GlyphID id;
    std::string name;
    char32_t codepoint;
};

#define Entry(id, codepoint) { GlyphID::id, #id, codepoint }

inline const std::array<GlyphName, static_cast<size_t>(GlyphID::Count)> GlyphNames = {{
    Entry(gClef, U'\uE050'),
    Entry(timeSig4, U'\uE084'),
    Entry(noteheadWhole, U'\uE0A2'),
}};

#undef Entry

struct MoveTo  { Point to; };
struct LineTo  { Point to; };
struct ConicTo { Point control; Point to; };
struct CubicTo { Point control1; Point control2; Point to; };

using PathCommand = std::variant<MoveTo, LineTo, ConicTo, CubicTo>;
using Path = std::vector<PathCommand>;

struct Glyph {
    GlyphID id;
    std::string_view name;
    char32_t codepoint;
    Path path;
    double advanceWidth;
    struct {
        Point NE;
        Point SW;
    } bBox;
};

struct EngravingDefaults {
    float staffLineThickness;
    float thinBarlineThickness;
    float legerLineThickness;
    float legerLineExtension;
};

struct MusicFont {
    EngravingDefaults engravingDefaults;
    std::unordered_map<GlyphID, Glyph> glyphs;

    static std::expected<MusicFont, std::string> load(const std::string &fontPath, const std::string &metadataPath);
};

template <>
struct std::formatter<GlyphID> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto e, std::format_context &ctx) const {
#define CASE(v) case GlyphID::v: return std::format_to(ctx.out(), "{}", #v)
        switch (e) {
            CASE(gClef);
            CASE(timeSig4);
            CASE(noteheadWhole);
        }
#undef CASE
    }
};
