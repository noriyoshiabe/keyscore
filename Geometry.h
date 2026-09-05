#pragma once

#include "MusicFont.h"
#include "Type.h"

#include <variant>
#include <vector>

struct LineGeometry {
    Point start;
    Point end;
    float thickness;
};

struct GlyphGeometry {
    Point origin;
    GlyphID glyphID;
};

struct BoxGeometry;

using Geometry = std::variant<LineGeometry, GlyphGeometry, BoxGeometry>;

struct BoxGeometry {
    Point origin;
    std::vector<Geometry> children;
};
