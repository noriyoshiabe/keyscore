#pragma once

#include "Document.h"
#include "Instrument.h"

#include <expected>
#include <string>
#include <string_view>

// The fields of the status area for the structure of the piece. See docs/input.md.
enum class StructureField {
    TimeSignature,
    KeySignature,
    Clef,
    Barline,
    PartBelow,
    PartAbove,
    Instrument,
    Notation,
};

struct TypedTimeSignature {
    int count;
    int unit;
};

struct TypedClef {
    ClefSign sign;
    int staffPosition;
};

// The keys of a field are typed as characters: digits, '/', upper case letters, and '-' and '^' for a flat and a sharp.

// "3/4".
std::expected<TypedTimeSignature, std::string> parseTimeSignature(std::string_view keys);
// The major key, with accidentals before the note name: "-E" is E flat major. Gives the fifths.
std::expected<int, std::string> parseKeySignature(std::string_view keys);
// "G", "F", "C" or "P", with the line from the bottom after it: "C4" is the tenor clef.
std::expected<TypedClef, std::string> parseClef(std::string_view keys);
// "R", "D" or "F".
std::expected<BarlineType, std::string> parseBarline(std::string_view keys);

// "G" a guitar, "GD" one in drop D, "B" a bass, "B5" one with five strings, "V" vocals or "K" a keyboard.
std::expected<Instrument, std::string> parseInstrument(std::string_view keys);

// "S" a five-line staff, "T" a tab staff or "B" both.
std::expected<StaffNotation, std::string> parseNotation(std::string_view keys);

// A name for the status bar, such as "Time signature".
std::string fieldName(StructureField field);
