#pragma once

#include "Geometry.h"
#include "Document.h"
#include "MusicFont.h"

class LayoutStrategy {
public:
    virtual ~LayoutStrategy() = default;
    virtual std::unique_ptr<Geometry> layout(Document &document, MusicFont &font) = 0;
};
