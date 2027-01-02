#include "StructureInput.h"

#include "Document.h"
#include "Instrument.h"

#include <charconv>
#include <expected>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

namespace {

std::optional<int> parseNumber(std::string_view text)
{
    int value = 0;
    auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (text.empty() || error != std::errc() || end != text.data() + text.size()) {
        return std::nullopt;
    }
    return value;
}

}

std::expected<TypedTimeSignature, std::string> parseTimeSignature(std::string_view keys)
{
    auto error = std::unexpected(std::format("{} is not a time signature", keys));
    auto slash = keys.find('/');
    if (slash == std::string_view::npos) {
        return error;
    }
    auto count = parseNumber(keys.substr(0, slash));
    auto unit = parseNumber(keys.substr(slash + 1));
    if (!count || !unit || *count < 1 || 99 < *count) {
        return error;
    }
    switch (*unit) {
    case 1:
    case 2:
    case 4:
    case 8:
    case 16:
    case 32:
    case 64:
        return TypedTimeSignature{*count, *unit};
    default:
        return error;
    }
}

std::expected<int, std::string> parseKeySignature(std::string_view keys)
{
    auto error = std::unexpected(std::format("{} is not a major key", keys));
    if (keys.empty()) {
        return error;
    }

    // The fifths of the key on each natural note: F is one flat, and each note a fifth higher has one sharp more.
    int fifths = 0;
    switch (keys.back()) {
    case 'F':
        fifths = -1;
        break;
    case 'C':
        fifths = 0;
        break;
    case 'G':
        fifths = 1;
        break;
    case 'D':
        fifths = 2;
        break;
    case 'A':
        fifths = 3;
        break;
    case 'E':
        fifths = 4;
        break;
    case 'B':
        fifths = 5;
        break;
    default:
        return error;
    }

    // A sharp on the tonic adds seven sharps, as F sharp major has six and F major one flat, and a flat seven flats.
    auto accidentals = keys.substr(0, keys.size() - 1);
    if (accidentals == "^") {
        fifths += 7;
    }
    else if (accidentals == "-") {
        fifths -= 7;
    }
    else if (accidentals != "" && accidentals != "0") {
        return error;
    }
    if (fifths < -7 || 7 < fifths) {
        return error;
    }
    return fifths;
}

std::expected<TypedClef, std::string> parseClef(std::string_view keys)
{
    auto error = std::unexpected(std::format("{} is not a clef", keys));
    if (keys.empty() || 2 < keys.size()) {
        return error;
    }

    ClefSign sign;
    int line = 0;
    switch (keys[0]) {
    case 'G':
        sign = ClefSign::G;
        line = 2;
        break;
    case 'F':
        sign = ClefSign::F;
        line = 4;
        break;
    case 'C':
        sign = ClefSign::C;
        line = 3;
        break;
    case 'P':
        sign = ClefSign::P;
        line = 3;
        break;
    default:
        return error;
    }
    if (keys.size() == 2) {
        if (keys[1] < '1' || '5' < keys[1]) {
            return error;
        }
        line = keys[1] - '0';
    }
    // The staff position counts steps from the middle line, two for each line.
    return TypedClef{sign, (line - 3) * 2};
}

std::expected<BarlineType, std::string> parseBarline(std::string_view keys)
{
    if (keys == "R") {
        return BarlineType::regular;
    }
    if (keys == "D") {
        return BarlineType::_double;
    }
    if (keys == "F") {
        return BarlineType::final;
    }
    return std::unexpected(std::format("{} is not a barline", keys));
}

std::expected<Instrument, std::string> parseInstrument(std::string_view keys)
{
    if (keys == "G") {
        return Guitar;
    }
    if (keys == "GD") {
        return GuitarDropD;
    }
    if (keys == "B") {
        return Bass4;
    }
    if (keys == "B5") {
        return Bass5;
    }
    if (keys == "V") {
        return Vocals;
    }
    if (keys == "K") {
        return Keyboard;
    }
    return std::unexpected(std::format("{} is not an instrument", keys));
}

std::expected<StaffNotation, std::string> parseNotation(std::string_view keys)
{
    if (keys == "S") {
        return StaffNotation::Standard;
    }
    if (keys == "T") {
        return StaffNotation::Tab;
    }
    if (keys == "B") {
        return StaffNotation::Both;
    }
    return std::unexpected(std::format("{} is not a notation", keys));
}

std::string fieldName(StructureField field)
{
    switch (field) {
    case StructureField::TimeSignature:
        return "Time signature";
    case StructureField::KeySignature:
        return "Key signature";
    case StructureField::Clef:
        return "Clef";
    case StructureField::Barline:
        return "Barline";
    case StructureField::PartBelow:
        return "Add a part below";
    case StructureField::PartAbove:
        return "Add a part above";
    case StructureField::Instrument:
        return "Instrument";
    case StructureField::Notation:
        return "Notation";
    }
    throw std::logic_error("Unknown StructureField");
}
