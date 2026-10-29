#pragma once

#include "Type.h"

// Where input goes. The indices address `document->parts[part]->staffs[staff]->voices[voice]`.
struct Cursor {
    int part = 0;
    int staff = 0;
    int voice = 0;
    Fraction time;

    bool operator==(const Cursor &other) const = default;
};
