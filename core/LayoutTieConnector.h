#pragma once

#include "Layout.h"

// Connects the pieces of a tied note within a system. Run it after the system has placed its measures.
class LayoutTieConnector {
public:
    void process(SystemLayout &system);
};
