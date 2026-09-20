#pragma once

#include "Layout.h"
#include "LayoutContext.h"

#include <memory>

class LayoutResolver {
public:
    std::shared_ptr<LayoutContext> ctx;
    std::shared_ptr<Layout> layout();
};
