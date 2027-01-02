#pragma once

#include "Path.h"

#include <expected>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// A font file opened with FreeType, which gives the outlines of its glyphs.
class FontFile {
public:
    struct Outline {
        Path path;
        float advanceWidth;
    };

    // The outlines are scaled so that one em is `em` wide.
    static std::expected<FontFile, std::string> open(const std::filesystem::path &path, float em);

    // The outline of the glyph that the font shows for a character it does not have, when it does not have `codepoint`.
    std::expected<Outline, std::string> outline(char32_t codepoint) const;
    // Every character that the font has.
    std::vector<char32_t> codepoints() const;

private:
    struct Face;

    explicit FontFile(std::shared_ptr<Face> face)
        : face(std::move(face)) {}

    std::shared_ptr<Face> face;
};
