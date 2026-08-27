#pragma once

#include <expected>
#include <vector>
#include <unordered_map>

#include "Type.h"

enum MusicGlyphDrawType {
    Move,
    Line,
    Conic,
    Cubic,
};

struct MusicGlyphDrawCommand {
    MusicGlyphDrawType type;
    std::vector<Point> points;
};

class MusicGlyph {
public:
    Rect bbox;
    std::vector<MusicGlyphDrawCommand> commands;

    static std::unordered_map<char16_t, MusicGlyph> glyphs;
    static std::expected<void, std::string> loadFont(const std::string &filepath);
};
