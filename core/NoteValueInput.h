#pragma once

#include "Document.h"

#include <expected>
#include <string>
#include <string_view>

// Reads a note value typed as keys: the denominator of the base value, then dots, as in "16" or "4..".
// See docs/input.md for the keys.
std::expected<NoteValue, std::string> parseNoteValue(std::string_view keys);

// A name for the status bar, such as "dotted quarter".
std::string noteValueName(const NoteValue &noteValue);
