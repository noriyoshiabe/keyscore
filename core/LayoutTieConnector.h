#pragma once

#include "Layout.h"

#include <memory>
#include <vector>

// Connects the pieces of a tied note. Run it after the systems have placed their measures.
class LayoutTieConnector {
public:
    void process(const std::vector<std::shared_ptr<SystemLayout>> &systems);
};
