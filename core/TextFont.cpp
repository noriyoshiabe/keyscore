#include "TextFont.h"

#include "FontFile.h"

#include <algorithm>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace {

// Not a character, so no font has it.
constexpr char32_t NoCharacter = 0xFFFF;

// Takes the first character off a UTF-8 text that is not empty.
// A byte that does not fit gives NoCharacter.
char32_t takeCharacter(std::string_view &text)
{
    auto first = static_cast<unsigned char>(text.front());
    text.remove_prefix(1);
    if (first < 0x80) {
        return first;
    }

    std::size_t rest = 0;
    char32_t character = 0;
    if ((first & 0xE0) == 0xC0) {
        rest = 1;
        character = first & 0x1F;
    }
    else if ((first & 0xF0) == 0xE0) {
        rest = 2;
        character = first & 0x0F;
    }
    else if ((first & 0xF8) == 0xF0) {
        rest = 3;
        character = first & 0x07;
    }
    else {
        return NoCharacter;
    }
    for (; 0 < rest; --rest) {
        if (text.empty() || (static_cast<unsigned char>(text.front()) & 0xC0) != 0x80) {
            return NoCharacter;
        }
        character = character << 6 | (static_cast<unsigned char>(text.front()) & 0x3F);
        text.remove_prefix(1);
    }
    return character;
}

}

std::expected<TextFont, std::string> TextFont::load(const std::filesystem::path &path)
{
    auto file = FontFile::open(path, 1);
    if (!file) {
        return std::unexpected(file.error());
    }

    TextFont font;
    for (auto codepoint : file->codepoints()) {
        auto outline = file->outline(codepoint);
        if (!outline) {
            return std::unexpected(outline.error());
        }
        font.glyphs.emplace(codepoint, Glyph{std::move(outline->path), outline->advanceWidth});
    }

    auto missing = file->outline(NoCharacter);
    if (!missing) {
        return std::unexpected(missing.error());
    }
    font.missing = {std::move(missing->path), missing->advanceWidth};

    for (auto &command : font.glyphsFor("H").front()->path) {
        auto y = std::visit([](auto &c) { return c.to.y; }, command);
        font.capitalHeight = std::max(font.capitalHeight, y);
    }
    return font;
}

std::vector<const TextFont::Glyph *> TextFont::glyphsFor(std::string_view text) const
{
    std::vector<const Glyph *> result;
    while (!text.empty()) {
        auto it = glyphs.find(takeCharacter(text));
        result.push_back(it == glyphs.end() ? &missing : &it->second);
    }
    return result;
}

float TextFont::width(std::string_view text) const
{
    float width = 0;
    for (auto *glyph : glyphsFor(text)) {
        width += glyph->advanceWidth;
    }
    return width;
}
