#include "FontFile.h"

#include "Path.h"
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
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

struct OutlineContext {
    // From font units.
    float scale;
    Path path{};
};

float scaled(OutlineContext *ctx, long ftVal)
{
    return static_cast<float>(ftVal) * ctx->scale;
}

int moveTo(const FT_Vector *to, void *user)
{
    auto *ctx = static_cast<OutlineContext *>(user);

    ctx->path.push_back(MoveTo{
        .to = {.x = scaled(ctx, to->x), .y = scaled(ctx, to->y)},
    });

    return 0;
}

int lineTo(const FT_Vector *to, void *user)
{
    auto *ctx = static_cast<OutlineContext *>(user);

    ctx->path.push_back(LineTo{
        .to = {.x = scaled(ctx, to->x), .y = scaled(ctx, to->y)},
    });

    return 0;
}

int conicTo(const FT_Vector *control, const FT_Vector *to, void *user)
{
    auto *ctx = static_cast<OutlineContext *>(user);

    ctx->path.push_back(ConicTo{
        .control = {.x = scaled(ctx, control->x), .y = scaled(ctx, control->y)},
        .to = {.x = scaled(ctx, to->x), .y = scaled(ctx, to->y)},
    });

    return 0;
}

int cubicTo(const FT_Vector *control1, const FT_Vector *control2, const FT_Vector *to, void *user)
{
    auto *ctx = static_cast<OutlineContext *>(user);

    ctx->path.push_back(CubicTo{
        .control1 = {.x = scaled(ctx, control1->x), .y = scaled(ctx, control1->y)},
        .control2 = {.x = scaled(ctx, control2->x), .y = scaled(ctx, control2->y)},
        .to = {.x = scaled(ctx, to->x), .y = scaled(ctx, to->y)},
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

}

struct FontFile::Face {
    std::vector<FT_Byte> data;
    float em = 1;
    FT_Library library = nullptr;
    FT_Face face = nullptr;

    Face() = default;
    Face(const Face &) = delete;
    Face &operator=(const Face &) = delete;
    ~Face()
    {
        FT_Done_Face(face);
        FT_Done_FreeType(library);
    }
};

std::expected<FontFile, std::string> FontFile::open(const std::filesystem::path &path, float em)
{
    auto face = std::make_shared<Face>();
    face->em = em;

    if (auto error = FT_Init_FreeType(&face->library)) {
        return std::unexpected(std::format("Failed to initialize FreeType.: {}", error));
    }

    // FreeType opens a path with fopen, which takes the code page of the system on Windows.
    // So the font is read here, and FreeType reads it from memory, which must stay until the face is closed.
    auto data = readFile(path);
    if (!data) {
        return std::unexpected(data.error());
    }
    face->data = std::move(*data);

    if (auto error = FT_New_Memory_Face(face->library, face->data.data(), static_cast<FT_Long>(face->data.size()), 0, &face->face)) {
        return std::unexpected(std::format("Failed to load font. path={}: {}", util::utf8(path), error));
    }
    return FontFile(std::move(face));
}

std::expected<FontFile::Outline, std::string> FontFile::outline(char32_t codepoint) const
{
    auto *ftFace = face->face;
    auto index = FT_Get_Char_Index(ftFace, static_cast<FT_ULong>(codepoint));

    if (auto error = FT_Load_Glyph(ftFace, index, FT_LOAD_NO_SCALE | FT_LOAD_NO_BITMAP)) {
        return std::unexpected(std::format("FT_Load_Glyph() failed. codepoint={:#X}: {}", static_cast<FT_ULong>(codepoint), error));
    }
    if (auto error = FT_Outline_Check(&ftFace->glyph->outline)) {
        return std::unexpected(std::format("FT_Outline_Check() failed. codepoint={:#X}: {}", static_cast<FT_ULong>(codepoint), error));
    }

    OutlineContext ctx = {.scale = face->em / static_cast<float>(ftFace->units_per_EM)};
    if (auto error = FT_Outline_Decompose(&ftFace->glyph->outline, &callbacks, &ctx)) {
        return std::unexpected(std::format("FT_Outline_Decompose() failed. codepoint={:#X}: {}", static_cast<FT_ULong>(codepoint), error));
    }
    return Outline{std::move(ctx.path), static_cast<float>(ftFace->glyph->metrics.horiAdvance) * ctx.scale};
}

std::vector<char32_t> FontFile::codepoints() const
{
    std::vector<char32_t> codepoints;
    FT_UInt index = 0;
    for (auto codepoint = FT_Get_First_Char(face->face, &index); index != 0; codepoint = FT_Get_Next_Char(face->face, codepoint, &index)) {
        codepoints.push_back(static_cast<char32_t>(codepoint));
    }
    return codepoints;
}
