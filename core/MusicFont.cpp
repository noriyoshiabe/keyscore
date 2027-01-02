#include "MusicFont.h"

#include "Util.h"

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H

#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace {

struct OutlineContext {
    float upm;
    Path path{};
};

float toEM(OutlineContext *ctx, long ftVal)
{
    return static_cast<float>(ftVal) / (ctx->upm / 4.0f);
}

int moveTo(const FT_Vector *to, void *user)
{
    auto *ctx = static_cast<OutlineContext *>(user);

    ctx->path.push_back(MoveTo{
        .to = {.x = toEM(ctx, to->x), .y = toEM(ctx, to->y)},
    });

    return 0;
}

int lineTo(const FT_Vector *to, void *user)
{
    auto *ctx = static_cast<OutlineContext *>(user);

    ctx->path.push_back(LineTo{
        .to = {.x = toEM(ctx, to->x), .y = toEM(ctx, to->y)},
    });

    return 0;
}

int conicTo(const FT_Vector *control, const FT_Vector *to, void *user)
{
    auto *ctx = static_cast<OutlineContext *>(user);

    ctx->path.push_back(ConicTo{
        .control = {.x = toEM(ctx, control->x), .y = toEM(ctx, control->y)},
        .to = {.x = toEM(ctx, to->x), .y = toEM(ctx, to->y)},
    });

    return 0;
}

int cubicTo(const FT_Vector *control1, const FT_Vector *control2, const FT_Vector *to, void *user)
{
    auto *ctx = static_cast<OutlineContext *>(user);

    ctx->path.push_back(CubicTo{
        .control1 = {.x = toEM(ctx, control1->x), .y = toEM(ctx, control1->y)},
        .control2 = {.x = toEM(ctx, control2->x), .y = toEM(ctx, control2->y)},
        .to = {.x = toEM(ctx, to->x), .y = toEM(ctx, to->y)},
    });

    return 0;
}

FT_Outline_Funcs callbacks = {
    .move_to = moveTo,
    .line_to = lineTo,
    .conic_to = conicTo,
    .cubic_to = cubicTo,
    .shift = 0,
    .delta = 0,
};

std::expected<json, std::string> loadMetadata(const std::filesystem::path &metadataPath);
std::expected<void, std::string> assignEngravingDefaults(json &engravingDefaults, MusicFont &font);
std::expected<void, std::string> assignGlyphsWithAnchors(json &glyphsWithAnchors, MusicFont &font);
std::expected<void, std::string> assignGlyphAdvanceWidth(json &glyphAdvanceWidths, Glyph &glyph);
std::expected<void, std::string> assignGlyphBBox(json &glyphBBoxes, Glyph &glyph);
std::expected<std::vector<FT_Byte>, std::string> readFile(const std::filesystem::path &path);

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

    FT_Error error;

    FT_Library library;
    error = FT_Init_FreeType(&library);
    if (error) {
        return std::unexpected(std::format("Failed to initialize FreeType.: {}", error));
    }
    auto libraryDisposer = util::scope_exit([&] { FT_Done_FreeType(library); });

    // FreeType opens a path with fopen, which takes the code page of the system on Windows.
    // So the font is read here, and FreeType reads it from memory.
    auto fontData = readFile(fontPath);
    if (!fontData) {
        return std::unexpected(fontData.error());
    }

    FT_Face face;
    error = FT_New_Memory_Face(library, fontData->data(), static_cast<FT_Long>(fontData->size()), 0, &face);
    if (error) {
        return std::unexpected(std::format("Failed to load font. fontPath={}: {}", util::utf8(fontPath), error));
    }
    auto faceDisposer = util::scope_exit([&] { FT_Done_Face(face); });

    for (const auto &glyphName : GlyphNames) {
        auto codepoint = static_cast<FT_ULong>(glyphName.id);
        auto index = FT_Get_Char_Index(face, codepoint);

        error = FT_Load_Glyph(face, index, FT_LOAD_NO_SCALE | FT_LOAD_NO_BITMAP);
        if (error) {
            return std::unexpected(std::format("FT_Load_Glyph() failed. codepoint={:#X}: {}", codepoint, error));
        }

        error = FT_Outline_Check(&face->glyph->outline);
        if (error) {
            return std::unexpected(std::format("FT_Outline_Check() failed. codepoint={:#X}: {}", codepoint, error));
        }

        OutlineContext ctx = {.upm = static_cast<float>(face->units_per_EM)};
        error = FT_Outline_Decompose(&face->glyph->outline, &callbacks, &ctx);
        if (error) {
            return std::unexpected(std::format("FT_Outline_Decompose() failed. codepoint={:#X}: {}", codepoint, error));
        }

        Glyph glyph = {
            .id = glyphName.id,
            .name = glyphName.name,
            .path = std::move(ctx.path),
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

std::expected<std::vector<FT_Byte>, std::string> readFile(const std::filesystem::path &path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        return std::unexpected(std::format("Failed to open file.: {}", util::utf8(path)));
    }
    std::vector<FT_Byte> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (file.bad()) {
        return std::unexpected(std::format("Failed to read file.: {}", util::utf8(path)));
    }
    return data;
}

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
