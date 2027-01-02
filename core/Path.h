#pragma once

#include "Type.h"

#include <variant>
#include <vector>

// The outline of a glyph, in closed subpaths that each start with a MoveTo.

struct MoveTo {
    Point to;
};
struct LineTo {
    Point to;
};
struct ConicTo {
    Point control;
    Point to;
};
struct CubicTo {
    Point control1;
    Point control2;
    Point to;
};

using PathCommand = std::variant<MoveTo, LineTo, ConicTo, CubicTo>;
using Path = std::vector<PathCommand>;
