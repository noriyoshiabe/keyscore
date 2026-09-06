#pragma once

#include "MNX.h"

class Document {
public:
    static Document fromMNX(const MNX &mnx);
};
