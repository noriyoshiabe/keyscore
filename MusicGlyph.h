#pragma once

#include <expected>
#include <vector>
#include <variant>
#include <unordered_map>

#include "Type.h"

struct MoveTo  { Point to; };
struct LineTo  { Point to; };
struct ConicTo { Point control; Point to; };
struct CubicTo { Point control1; Point control2; Point to; };

using PathCommand = std::variant<MoveTo, LineTo, ConicTo, CubicTo>;
using Path = std::vector<PathCommand>;

class MusicGlyph {
public:
    char32_t codepoint;
    Path path;

    static std::expected<void, std::string> load(const std::string &fontPath);
    static std::unordered_map<char32_t, MusicGlyph> glyphs;
};
