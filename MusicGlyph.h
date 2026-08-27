#pragma once

#include <expected>
#include <vector>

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
    char16_t charCode;
    std::vector<MusicGlyphDrawCommand> commands;

    static std::expected<std::vector<MusicGlyph>, std::string> loadFont(const std::string &filepath);
};
