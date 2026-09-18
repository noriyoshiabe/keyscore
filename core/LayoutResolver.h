#pragma once

#include "LayoutContext.h"

class LayoutResolver {
public:
    std::shared_ptr<LayoutContext> ctx;

    void layout();
};
