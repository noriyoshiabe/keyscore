#pragma once

#include "Layout.h"

class LayoutAligner {
public:
    void process(MeasureLayout &measureLayout);

private:
    void resizeContainer(Layout &layout, float width);
};
