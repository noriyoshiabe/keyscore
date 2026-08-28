#include "MusicGlyph.h"

#include <format>
#include <unordered_map>
#include <vector>

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H

inline double toPixel(long ftVal) {
    return static_cast<double>(ftVal) / 64.0;
}

static int moveTo(const FT_Vector *to, void *user)
{
    auto *glyph = static_cast<MusicGlyph *>(user);

    glyph->path.push_back(MoveTo{
        .to = { .x = toPixel(to->x), .y = -toPixel(to->y) },
    });

    return 0;
}

static int lineTo(const FT_Vector *to, void *user)
{
    auto *glyph = static_cast<MusicGlyph *>(user);

    glyph->path.push_back(LineTo{
        .to = { .x = toPixel(to->x), .y = -toPixel(to->y) },
    });

    return 0;
}

static int conicTo(const FT_Vector *control, const FT_Vector *to, void *user)
{
    auto *glyph = static_cast<MusicGlyph *>(user);

    glyph->path.push_back(ConicTo{
        .control = { .x = toPixel(control->x), .y = -toPixel(control->y) },
        .to = { .x = toPixel(to->x), .y = -toPixel(to->y) },
    });

    return 0;
}

static int cubicTo(const FT_Vector *control1, const FT_Vector *control2, const FT_Vector *to, void *user)
{
    auto *glyph = static_cast<MusicGlyph *>(user);

    glyph->path.push_back(CubicTo{
        .control1 = { .x = toPixel(control1->x), .y = -toPixel(control1->y) },
        .control2 = { .x = toPixel(control2->x), .y = -toPixel(control2->y) },
        .to = { .x = toPixel(to->x), .y = -toPixel(to->y) },
    });

    return 0;
}

static FT_Outline_Funcs callbacks = {
    .move_to = moveTo,
    .line_to = lineTo,
    .conic_to = conicTo,
    .cubic_to = cubicTo,
    .shift = 0,
    .delta = 0,
};

std::unordered_map<char32_t, MusicGlyph> MusicGlyph::glyphs;

std::expected<void, std::string> MusicGlyph::load(const std::string &fontPath)
{
    FT_Library library;
    FT_Error err;

    err = FT_Init_FreeType(&library);
    if (err) {
        return std::unexpected(std::format("Failed to initialize FreeType.: {}", err));
    }

    FT_Face face;
    err = FT_New_Face(library, fontPath.c_str(), 0, &face);
    if (err) {
        return std::unexpected(std::format("Failed to load font. filepath={}: {}", fontPath, err));
    }

    FT_UInt glyphIndex = 0;
    FT_ULong codepoint = FT_Get_First_Char(face, &glyphIndex);

    while (glyphIndex != 0) {
        if (0xFFFF < codepoint) {
            codepoint = FT_Get_Next_Char(face, codepoint, &glyphIndex);
            continue;
        }

        MusicGlyph glyph = { .codepoint = static_cast<char32_t>(codepoint) };

        err = FT_Load_Glyph(face, glyphIndex, FT_LOAD_NO_SCALE | FT_LOAD_NO_BITMAP);
        if (err) {
            return std::unexpected(std::format("FT_Load_Glyph() failed. codepoint={:#X}: {}", codepoint, err));
        }

        err = FT_Outline_Check(&face->glyph->outline);
        if (err) {
            return std::unexpected(std::format("FT_Outline_Check() failed. codepoint={:#X}: {}", codepoint, err));
        }

        err = FT_Outline_Decompose(&face->glyph->outline, &callbacks, &glyph);
        if (err) {
            return std::unexpected(std::format("FT_Outline_Decompose() failed. codepoint={:#X}: {}", codepoint, err));
        }

        glyphs[codepoint] = std::move(glyph);

        codepoint = FT_Get_Next_Char(face, codepoint, &glyphIndex);
    }

    FT_Done_Face(face);
    FT_Done_FreeType(library);

    return {};
}
