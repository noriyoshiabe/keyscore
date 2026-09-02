#pragma once

#include <cstdint>
#include <optional>
#include <vector>
#include <variant>
#include <expected>

struct MNXMetadata {
    int version;
};

enum class BarlineType {
    regular,
    __unknown__,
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
    __unknown__,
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
    __unknown__,
};

struct NoteValue {
    NoteValueBase base;
    std::optional<uint8_t> dots;
};

enum class NoteStep {
    A, B, C, D, E, F, G,
    __unknown__,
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
    MNXMetadata mnx;
    GlobalData global;
    std::vector<SystemLayout> layouts;
    std::vector<Part> parts;
    std::vector<Score> scores;

    static std::expected<Document, std::string> load(const std::string &filepath);
    std::string dump();
};
