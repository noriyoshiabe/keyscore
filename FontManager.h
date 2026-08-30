#pragma once

#include <expected>
#include <unordered_map>
#include <nlohmann/json.hpp>
using json = nlohmann::json;

#include "EngravingDefaults.h"
#include "Glyph.h"

class FontManager {
public:
    static FontManager& instance() {
        static FontManager instance;
        return instance;
    }

    FontManager(const FontManager&) = delete;
    FontManager& operator=(const FontManager&) = delete;
    FontManager(FontManager&&) = delete;
    FontManager& operator=(FontManager&&) = delete;

    EngravingDefaults engravingDefaults;
    std::unordered_map<GlyphID, Glyph> glyphs;

    std::expected<void, std::string> load(const std::string &fontPath, const std::string &metadataPath);

private:
    FontManager() = default;
    ~FontManager() = default;

    std::expected<json, std::string> loadMetadata(const std::string &metadataPath);
    std::expected<void, std::string> assignEngravingDefaults(json &metadata);
    std::expected<void, std::string> assignGlyphAdvanceWidth(json &glyphAdvanceWidths, Glyph &glyph);
    std::expected<void, std::string> assignGlyphBBox(json &glyphBBoxes, Glyph &glyph);
};
