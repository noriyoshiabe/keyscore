#pragma once

#include "Layout.h"

class LayoutAligner {
public:
    void process(Layout &layout);

private:
    void alignMeasure(MeasureLayout &measureLayout);
    void resizeContainer(Layout &layout, float width);
};
