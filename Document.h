#pragma once

#include <cstdint>
#include <vector>
#include <variant>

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
    Barline barline;
    TimeSignature time;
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
    uint8_t dots;
};

enum class NoteStep {
    A, B, C, D, E, F, G,
};

struct Pitch {
    int8_t alter;
    int8_t octave;
    NoteStep step;
};

struct Note {
    Pitch pitch;
};

struct Event {
    NoteValue duration;
    std::vector<Note> notes;
};

using SequenceContent = std::variant<Event>;

struct Sequence {
    std::vector<SequenceContent> content;
};

struct PartMeasure {
    std::vector<PositionedClef> clefs;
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
};
