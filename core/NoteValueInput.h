#pragma once

#include "Document.h"

#include <expected>
#include <optional>
#include <string>
#include <string_view>

// A note value as it is typed: the written value, and the ratio of a tuplet.
struct TypedNoteValue {
    NoteValue value;
    std::optional<TupletRatio> tuplet;
};

// Reads a note value typed as keys: the denominator of the base value, then dots, then `/` and a tuplet number,
// as in "16", "4.." or "8/3". See docs/input.md for the keys.
std::expected<TypedNoteValue, std::string> parseNoteValue(std::string_view keys);

// A name for the status bar, such as "dotted quarter" or "eighth 3:2".
std::string noteValueName(const NoteValue &noteValue, std::optional<TupletRatio> tuplet = std::nullopt);
