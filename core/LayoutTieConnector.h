#pragma once

#include "Layout.h"

// Connects the pieces of a tied note. Run it after LayoutAligner, which decides the x of the notes.
class LayoutTieConnector {
public:
    void process(Layout &layout);
};
