#pragma once

#include "Layout.h"

class LayoutAligner {
public:
    void process(ColumnsLayout &columnsLayout);

private:
    void resizeContainer(Layout &layout, float width);
};
