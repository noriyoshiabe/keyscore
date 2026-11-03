#pragma once

#include "Layout.h"
#include "LayoutContext.h"

#include <memory>

class LayoutAligner {
public:
    LayoutAligner(std::shared_ptr<LayoutContext> ctx)
        : ctx(ctx) {}

    std::shared_ptr<LayoutContext> ctx;

    void process(Layout &layout);

private:
    void alignMeasure(MeasureLayout &measureLayout);
};
