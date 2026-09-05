#pragma once

#include "Document.h"
#include "Geometry.h"

class LayoutEngine {
public:
    std::unique_ptr<Geometry> layout(Document &document);
};
