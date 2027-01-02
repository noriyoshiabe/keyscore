#pragma once

#include "Path.h"

#include <expected>
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

// The font of the text in a score, such as the names of parts.
// Widths and outlines are for a text with an em of 1. Kerning is left out.
// See docs/decisions/0078-text-font.md.
class TextFont {
public:
    struct Glyph {
        Path path;
        float advanceWidth;
    };

    static std::expected<TextFont, std::string> load(const std::filesystem::path &path);

    // The glyphs of a UTF-8 text, from left to right. A character that the font does not have gets a box.
    std::vector<const Glyph *> glyphsFor(std::string_view text) const;
    float width(std::string_view text) const;
    // The height of a capital letter above the baseline.
    float capHeight() const { return capitalHeight; }

private:
    std::unordered_map<char32_t, Glyph> glyphs;
    Glyph missing;
    float capitalHeight = 0;
};
