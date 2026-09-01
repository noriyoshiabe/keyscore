#pragma once

#include <cstdint>
#include <optional>
#include <vector>
#include <variant>
#include <format>

enum class BarlineType {
    regular,
};

struct Barline {
    BarlineType type;
};

struct TimeSignature {
    uint8_t count;
    uint8_t unit;
};

struct MeasureGlobal {
    std::optional<Barline> barline;
    std::optional<TimeSignature> time;
};

struct GlobalData {
    std::vector<MeasureGlobal> measures;
};

enum class ClefSign {
    C, F, G,
};

struct Clef {
    ClefSign sign;
    int8_t staffPosition;
};

struct PositionedClef {
    Clef clef;
};

enum class NoteValueBase {
    _1024th, _128th, _16th, _2048th, _256th, _32nd, _4096th, _512th, _64th,
    breve, duplexMaxima, eighth, half, longa, maxima, quarter, whole,
};

struct NoteValue {
    NoteValueBase base;
    std::optional<uint8_t> dots;
};

enum class NoteStep {
    A, B, C, D, E, F, G,
};

struct Pitch {
    std::optional<int8_t> alter;
    int8_t octave;
    NoteStep step;
};

struct Note {
    Pitch pitch;
};

struct Event {
    NoteValue duration;
    std::optional<std::vector<Note>> notes;
};

using SequenceContent = std::variant<Event>;

struct Sequence {
    std::vector<SequenceContent> content;
};

struct PartMeasure {
    std::optional<std::vector<PositionedClef>> clefs;
    std::vector<Sequence> sequences;
};

struct Part {
    std::vector<PartMeasure> measures;
};

struct StaffSource {
    // ID part; -> Part
};

struct Staff {
    std::vector<Staff> sources;
};

using SystemLayoutContent = std::variant<Staff>;

struct SystemLayout {
    SystemLayoutContent content;
};

struct System {
    // ID layout; -> SystemLayout
    // ID measure; -> MeasureGlobal
};

struct Page {
    std::vector<System> systems;
};

struct Score {
    std::vector<Page> pages;
};

struct Document {
    GlobalData global;
    std::vector<SystemLayout> layouts;
    std::vector<Part> parts;
    std::vector<Score> scores;

    std::string toString() const;
};

template <>
struct std::formatter<Document> {
    constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }
    auto format(const Document &doc, std::format_context &ctx) const {
        return std::format_to(ctx.out(), "{}", doc.toString());
    }
};

#define DeclareEnumFormatter(EnumType) \
    std::string_view toString(EnumType e); \
    template <> \
    struct std::formatter<EnumType> { \
        constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); } \
        auto format(const EnumType &e, std::format_context &ctx) const { \
            return std::format_to(ctx.out(), "{}", toString(e)); \
        } \
    }

DeclareEnumFormatter(BarlineType);
DeclareEnumFormatter(ClefSign);
DeclareEnumFormatter(NoteValueBase);
DeclareEnumFormatter(NoteStep);

#undef DeclareEnumFormatter
