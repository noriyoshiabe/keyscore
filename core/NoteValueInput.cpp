#include "NoteValueInput.h"

#include "Document.h"
#include "Type.h"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

std::optional<NoteValueBase> baseForDenominator(std::string_view denominator)
{
    if (denominator == "1") {
        return NoteValueBase::whole;
    }
    if (denominator == "2") {
        return NoteValueBase::half;
    }
    if (denominator == "4") {
        return NoteValueBase::quarter;
    }
    if (denominator == "8") {
        return NoteValueBase::eighth;
    }
    if (denominator == "16") {
        return NoteValueBase::_16th;
    }
    if (denominator == "32") {
        return NoteValueBase::_32nd;
    }
    if (denominator == "64") {
        return NoteValueBase::_64th;
    }
    if (denominator == "128") {
        return NoteValueBase::_128th;
    }
    return std::nullopt;
}

// A tuplet of n fits n notes into the time of the largest power of two below n: 3:2, 5:4, 6:4, 7:4, 9:8.
// A power of two is not a tuplet number, and the largest number keeps the ratio readable.
std::optional<TupletRatio> tupletRatioFor(std::string_view number)
{
    constexpr int MaxNumber = 31;

    if (number.empty() || 2 < number.size() || number.find_first_not_of("0123456789") != std::string_view::npos) {
        return std::nullopt;
    }
    auto actual = std::stoi(std::string(number));
    if (actual < 3 || MaxNumber < actual || (actual & (actual - 1)) == 0) {
        return std::nullopt;
    }
    auto normal = 1;
    while (normal * 2 < actual) {
        normal *= 2;
    }
    return TupletRatio{actual, normal};
}

std::string baseName(NoteValueBase base)
{
    switch (base) {
    case NoteValueBase::_128th:
        return "128th";
    case NoteValueBase::_64th:
        return "64th";
    case NoteValueBase::_32nd:
        return "32nd";
    case NoteValueBase::_16th:
        return "16th";
    case NoteValueBase::eighth:
        return "eighth";
    case NoteValueBase::quarter:
        return "quarter";
    case NoteValueBase::half:
        return "half";
    case NoteValueBase::whole:
        return "whole";
    case NoteValueBase::breve:
        return "breve";
    case NoteValueBase::longa:
        return "longa";
    case NoteValueBase::maxima:
        return "maxima";
    case NoteValueBase::duplexMaxima:
        return "duplex maxima";
    }
    throw std::logic_error("Unknown NoteValueBase");
}

}

std::expected<TypedNoteValue, std::string> parseNoteValue(std::string_view keys)
{
    auto error = std::unexpected(std::format("{} is not a note value", keys));

    auto slash = keys.find('/');
    std::optional<TupletRatio> tuplet;
    if (slash != std::string_view::npos) {
        tuplet = tupletRatioFor(keys.substr(slash + 1));
        if (!tuplet) {
            return error;
        }
    }

    auto value = keys.substr(0, slash);
    auto dotsBegin = value.find('.');
    auto denominator = value.substr(0, dotsBegin);
    auto dots = dotsBegin == std::string_view::npos ? std::string_view() : value.substr(dotsBegin);

    // More dots than this are not used in practice, and the limit keeps the shift below in range.
    constexpr std::size_t MaxDots = 4;

    auto base = baseForDenominator(denominator);
    if (!base || dots.find_first_not_of('.') != std::string_view::npos || MaxDots < dots.size()) {
        return error;
    }

    // n dots add half of the value before each: 1 + 1/2 + ... + 1/2^n = (2^(n+1) - 1) / 2^n of the base.
    auto n = static_cast<int64_t>(dots.size());
    auto unit = Fraction(1, std::stoll(std::string(denominator)));
    auto time = unit * Fraction((int64_t(1) << (n + 1)) - 1, int64_t(1) << n);
    return TypedNoteValue{NoteValue{.time = time, .base = *base, .dots = static_cast<int>(n)}, tuplet};
}

std::string noteValueName(const NoteValue &noteValue, std::optional<TupletRatio> tuplet)
{
    std::string name;
    switch (noteValue.dots) {
    case 0:
        name = baseName(noteValue.base);
        break;
    case 1:
        name = "dotted " + baseName(noteValue.base);
        break;
    case 2:
        name = "double dotted " + baseName(noteValue.base);
        break;
    default:
        name = std::format("{}-dotted {}", noteValue.dots, baseName(noteValue.base));
        break;
    }
    if (tuplet) {
        name += std::format(" {}:{}", tuplet->actual, tuplet->normal);
    }
    return name;
}
