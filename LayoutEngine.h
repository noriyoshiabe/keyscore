#pragma once

#include "Geometry.h"
#include "Document.h"
#include "MusicFont.h"

class LayoutEngine {
public:
    std::unique_ptr<Geometry> layout(Document &document, MusicFont &font);
};
