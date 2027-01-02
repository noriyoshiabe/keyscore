#include "MusicFont.h"

#include "FontFile.h"
#include "Util.h"

#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>
#include <utility>

namespace {

std::expected<json, std::string> loadMetadata(const std::filesystem::path &metadataPath);
std::expected<void, std::string> assignEngravingDefaults(json &engravingDefaults, MusicFont &font);
std::expected<void, std::string> assignGlyphsWithAnchors(json &glyphsWithAnchors, MusicFont &font);
std::expected<void, std::string> assignGlyphAdvanceWidth(json &glyphAdvanceWidths, Glyph &glyph);
std::expected<void, std::string> assignGlyphBBox(json &glyphBBoxes, Glyph &glyph);

}

std::expected<MusicFont, std::string> MusicFont::load(const std::filesystem::path &fontPath, const std::filesystem::path &metadataPath)
{
    auto jsonResult = loadMetadata(metadataPath);
    if (!jsonResult) {
        return std::unexpected(jsonResult.error());
    }

    MusicFont font;

    json metadata = std::move(jsonResult.value());

    json engravingDefaults = metadata["engravingDefaults"];
    json glyphsWithAnchors = metadata["glyphsWithAnchors"];
    json glyphAdvanceWidths = metadata["glyphAdvanceWidths"];
    json glyphBBoxes = metadata["glyphBBoxes"];

    auto result = assignEngravingDefaults(engravingDefaults, font);
    if (!result) {
        return std::unexpected(result.error());
    }

    result = assignGlyphsWithAnchors(glyphsWithAnchors, font);
    if (!result) {
        return std::unexpected(result.error());
    }

    // One em of a SMuFL font is the height of a staff, which is 4 staff spaces.
    auto file = FontFile::open(fontPath, 4);
    if (!file) {
        return std::unexpected(file.error());
    }

    for (const auto &glyphName : GlyphNames) {
        auto outline = file->outline(static_cast<char32_t>(glyphName.id));
        if (!outline) {
            return std::unexpected(outline.error());
        }

        Glyph glyph = {
            .id = glyphName.id,
            .name = glyphName.name,
            .path = std::move(outline->path),
        };

        result = assignGlyphAdvanceWidth(glyphAdvanceWidths, glyph);
        if (!result) {
            return std::unexpected(result.error());
        }

        result = assignGlyphBBox(glyphBBoxes, glyph);
        if (!result) {
            return std::unexpected(result.error());
        }

        font.glyphs.emplace(glyph.id, glyph);
    }

    return font;
}

namespace {

std::expected<json, std::string> loadMetadata(const std::filesystem::path &metadataPath)
{
    std::ifstream metadataFile(metadataPath);
    if (!metadataFile.is_open()) {
        return std::unexpected(std::format("Failed to open metadata file.: {}", util::utf8(metadataPath)));
    }

    json metadata;

    try {
        metadata = json::parse(metadataFile);
    }
    catch (const json::parse_error &e) {
        return std::unexpected(std::format("Failed to parse metadata file.: {}", util::utf8(metadataPath)));
    }

    if (!metadata.is_object()) {
        return std::unexpected("JSON root is not an object.");
    }

#define Validate(attr) \
    if (!metadata.contains(attr)) { \
        return std::unexpected(attr " does not exist in the metadata."); \
    } \
    if (!metadata[attr].is_object()) { \
        return std::unexpected(attr " is not an object."); \
    }

    Validate("engravingDefaults");
    Validate("glyphsWithAnchors");
    Validate("glyphAdvanceWidths");
    Validate("glyphBBoxes");

#undef Validate

    return metadata;
}

std::expected<void, std::string> assignEngravingDefaults(json &engravingDefaults, MusicFont &font)
{
#define Assign(attr) \
    if (!engravingDefaults.contains(#attr)) \
        return std::unexpected(#attr " does not exist in the engravingDefaults."); \
    if (!engravingDefaults[#attr].is_number()) \
        return std::unexpected(#attr " is not a number."); \
    \
    font.engravingDefaults.attr = engravingDefaults[#attr]

    Assign(staffLineThickness);
    Assign(thinBarlineThickness);
    Assign(thickBarlineThickness);
    Assign(barlineSeparation);
    Assign(thinThickBarlineSeparation);
    Assign(legerLineThickness);
    Assign(legerLineExtension);
    Assign(stemThickness);
    Assign(beamThickness);
    Assign(beamSpacing);
    Assign(tieEndpointThickness);
    Assign(tieMidpointThickness);
    Assign(slurEndpointThickness);
    Assign(slurMidpointThickness);
    Assign(tupletBracketThickness);
    Assign(bracketThickness);

#undef Assign

    return {};
}

std::expected<void, std::string> assignGlyphsWithAnchors(json &glyphsWithAnchors, MusicFont &font)
{
#define Assign(attrJson, attrAnchor) \
    { \
        if (!glyphsWithAnchors.contains(#attrJson)) \
            return std::unexpected(#attrJson " does not exist in the glyphsWithAnchors."); \
        if (!glyphsWithAnchors[#attrJson].is_object()) \
            return std::unexpected(#attrJson " is not a number."); \
        auto attrJson = glyphsWithAnchors[#attrJson]; \
        if (!attrJson.contains(#attrAnchor)) \
            return std::unexpected(#attrAnchor " does not exist in the " #attrJson); \
        auto attrAnchor = attrJson[#attrAnchor]; \
        if (!attrAnchor.is_array()) \
            return std::unexpected(#attrJson " of " #attrAnchor " is not an array."); \
        if (2 != attrAnchor.get<json::array_t>().size()) \
            return std::unexpected("size of " #attrAnchor " for " #attrJson " is not valid."); \
        font.glyphsWithAnchors.attrJson.attrAnchor.x = attrAnchor[0]; \
        font.glyphsWithAnchors.attrJson.attrAnchor.y = attrAnchor[1]; \
    }

    Assign(noteheadBlack, stemUpSE);
    Assign(noteheadBlack, stemDownNW);
    Assign(noteheadHalf, stemUpSE);
    Assign(noteheadHalf, stemDownNW);
    Assign(flag8thUp, stemUpNW);
    Assign(flag16thUp, stemUpNW);
    Assign(flag32ndUp, stemUpNW);
    Assign(flag64thUp, stemUpNW);
    Assign(flag128thUp, stemUpNW);
    Assign(flag8thDown, stemDownSW);
    Assign(flag16thDown, stemDownSW);
    Assign(flag32ndDown, stemDownSW);
    Assign(flag64thDown, stemDownSW);
    Assign(flag128thDown, stemDownSW);

#undef Assign

    return {};
}

std::expected<void, std::string> assignGlyphAdvanceWidth(json &glyphAdvanceWidths, Glyph &glyph)
{
    if (!glyphAdvanceWidths.contains(glyph.name))
        return std::unexpected(std::format("{} does not exist in the glyphAdvanceWidths.", glyph.name));
    if (!glyphAdvanceWidths[glyph.name].is_number())
        return std::unexpected(std::format("glyphAdvanceWidth of {} is not a number.", glyph.name));

    glyph.advanceWidth = glyphAdvanceWidths[glyph.name];

    return {};
}

std::expected<void, std::string> assignGlyphBBox(json &glyphBBoxes, Glyph &glyph)
{
    if (!glyphBBoxes.contains(glyph.name))
        return std::unexpected(std::format("{} does not exist in the glyphBBoxes.", glyph.name));
    if (!glyphBBoxes[glyph.name].is_object())
        return std::unexpected(std::format("glyphBBoxes of {} is not a object.", glyph.name));

    auto bBoxData = glyphBBoxes[glyph.name];

#define Assign(attrJson, attrGlyph) \
    if (!bBoxData.contains(#attrJson)) \
        return std::unexpected(std::format(#attrJson " does not exist in the glyphBBoxes of {}.", glyph.name)); \
    \
    auto attrJson = bBoxData[#attrJson]; \
    if (!attrJson.is_array()) \
        return std::unexpected(std::format(#attrJson " of {} is not an array.", glyph.name)); \
    if (2 != attrJson.get<json::array_t>().size()) \
        return std::unexpected(std::format("size of " #attrJson " for {} is not valid.", glyph.name)); \
    \
    glyph.bBox.attrGlyph.x = attrJson[0]; \
    glyph.bBox.attrGlyph.y = attrJson[1]

    Assign(bBoxNE, NE);
    Assign(bBoxSW, SW);

#undef Assign

    return {};
}

}
