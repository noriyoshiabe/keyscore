#pragma once

#include "Document.h"
#include "Type.h"

// Where input goes. The indices address `document->parts[part]->staffs[staff]->voices[voice]`.
struct Cursor {
    int part = 0;
    int staff = 0;
    int voice = 0;
    Fraction time;
    // The kind of row that the cursor is on. A staff without that row has the cursor on its only row.
    // See Editor::cursorRow.
    StaffRow row = StaffRow::Standard;
    // The string on a tab row, from 1. A string past the tuning stands for its last string.
    // See Editor::cursorString.
    int string = 1;

    bool operator==(const Cursor &other) const = default;
};
