#include "MusicGlyph.h"
#include "Type.h"

#include <format>
#include <vector>

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H
#include FT_BBOX_H

inline double toPixel(long ftVal) {
    return static_cast<double>(ftVal) / 64.0;
}

static int moveTo(const FT_Vector *to, void *user)
{
    auto *glyph = static_cast<MusicGlyph *>(user);

    glyph->commands.push_back(MusicGlyphDrawCommand{
        .type = MusicGlyphDrawType::Move,
        .points = {
            { .x = toPixel(to->x), .y = -toPixel(to->y) },
        },
    });

    return 0;
}

static int lineTo(const FT_Vector *to, void *user)
{
    auto *glyph = static_cast<MusicGlyph *>(user);

    glyph->commands.push_back(MusicGlyphDrawCommand{
        .type = MusicGlyphDrawType::Line,
        .points = {
            { .x = toPixel(to->x), .y = -toPixel(to->y) },
        },
    });

    return 0;
}

static int conicTo(const FT_Vector *control, const FT_Vector *to, void *user)
{
    auto *glyph = static_cast<MusicGlyph *>(user);

    glyph->commands.push_back(MusicGlyphDrawCommand{
        .type = MusicGlyphDrawType::Conic,
        .points = {
            { .x = toPixel(control->x), .y = -toPixel(control->y) },
            { .x = toPixel(to->x), .y = -toPixel(to->y) },
        },
    });

    return 0;
}

static int cubicTo(const FT_Vector *control1, const FT_Vector *control2, const FT_Vector *to, void *user)
{
    auto *glyph = static_cast<MusicGlyph *>(user);

    std::vector<Point> points;

    glyph->commands.push_back(MusicGlyphDrawCommand{
        .type = MusicGlyphDrawType::Cubic,
        .points = {
            { .x = toPixel(control1->x), .y = -toPixel(control1->y) },
            { .x = toPixel(control2->x), .y = -toPixel(control2->y) },
            { .x = toPixel(to->x), .y = -toPixel(to->y) },
        },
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

std::unordered_map<char16_t, MusicGlyph> MusicGlyph::glyphs;

std::expected<void, std::string> MusicGlyph::loadFont(const std::string &filepath)
{
    FT_Library library;
    FT_Error err;

    err = FT_Init_FreeType(&library);
    if (err) {
        return std::unexpected(std::format("Failed to initialize FreeType.: {}", err));
    }

    FT_Face face;
    err = FT_New_Face(library, filepath.c_str(), 0, &face);
    if (err) {
        return std::unexpected(std::format("Failed to load font. filepath={}: {}", filepath, err));
    }

    FT_UInt glyphIndex = 0;
    FT_ULong charCode = FT_Get_First_Char(face, &glyphIndex);

    while (glyphIndex != 0) {
        if (0xFFFF < charCode) {
            charCode = FT_Get_Next_Char(face, charCode, &glyphIndex);
            continue;
        }

        MusicGlyph glyph;

        err = FT_Load_Glyph(face, glyphIndex, FT_LOAD_NO_SCALE | FT_LOAD_NO_BITMAP);
        if (err) {
            return std::unexpected(std::format("FT_Load_Glyph() failed. charCode={:#X}: {}", charCode, err));
        }

        err = FT_Outline_Check(&face->glyph->outline);
        if (err) {
            return std::unexpected(std::format("FT_Outline_Check() failed. charCode={:#X}: {}", charCode, err));
        }

        FT_BBox bb;
        err = FT_Outline_Get_BBox(&face->glyph->outline, &bb);
        if (err) {
            return std::unexpected(std::format("FT_Outline_Get_BBox() failed. charCode={:#X}: {}", charCode, err));
        }

        auto x1 = toPixel(bb.xMin);
        auto y1 = -toPixel(bb.yMax); // flip Y
        auto x2 = toPixel(bb.xMax);
        auto y2 = -toPixel(bb.yMin); // flip Y

        glyph.bbox = {
            .origin {
                .x = x1,
                .y = y1,
            },
            .size {
                .width = toPixel(x2 - x1),
                .height = toPixel(y2 - y1),
            },
        };

        err = FT_Outline_Decompose(&face->glyph->outline, &callbacks, &glyph);
        if (err) {
            return std::unexpected(std::format("FT_Outline_Decompose() failed. charCode={:#X}: {}", charCode, err));
        }

        MusicGlyph::glyphs[charCode] = std::move(glyph);

        charCode = FT_Get_Next_Char(face, charCode, &glyphIndex);
    }

    FT_Done_Face(face);
    FT_Done_FreeType(library);

    return {};
}
