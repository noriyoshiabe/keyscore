#pragma once

#include "Document.h"
#include "Layout.h"

#include <memory>
#include <vector>

// Finds the notes and rests of each tuplet in the placed systems, and gives the systems its bracket to draw.
class LayoutTupletConnector {
public:
    void process(const Document &document, const std::vector<std::shared_ptr<SystemLayout>> &systems);
};
