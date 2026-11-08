#pragma once

#include "Document.h"
#include "Layout.h"

#include <memory>
#include <vector>

// Finds where each slur of the document starts and ends in the placed systems, and gives them to the systems to draw.
class LayoutSlurConnector {
public:
    void process(const Document &document, const std::vector<std::shared_ptr<SystemLayout>> &systems);
};
