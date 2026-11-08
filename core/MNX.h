#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <variant>
#include <vector>

struct MNX {
    struct MNXMetadata {
        int version;
    };

    struct Barline {
        std::string type;
    };

    struct TimeSignature {
        int count;
        int unit;
    };

    struct KeySignature {
        int fifths;
    };

    struct MeasureGlobal {
        std::optional<Barline> barline;
        std::optional<KeySignature> key;
        std::optional<TimeSignature> time;
    };

    struct GlobalData {
        std::vector<MeasureGlobal> measures;
    };

    struct Clef {
        std::string sign;
        int staffPosition;
    };

    // Keyscore does not read `graceIndex` yet.
    struct RhythmicPosition {
        std::array<int64_t, 2> fraction;
    };

    struct PositionedClef {
        Clef clef;
        std::optional<RhythmicPosition> position;
    };

    struct NoteValue {
        std::string base;
        std::optional<int> dots;
    };

    struct Pitch {
        std::optional<int> alter;
        int octave;
        std::string step;
    };

    struct Note {
        Pitch pitch;
    };

    struct Event {
        NoteValue duration;
        std::optional<std::vector<Note>> notes;
    };

    struct NoteValueQuantity {
        NoteValue duration;
        int multiple;
    };

    // Keyscore reads only what it needs to skip these and keep the time of what follows.
    struct Grace {};

    // `inner` plays in the time of `outer`.
    // TODO: Read grace notes and nested tuplets inside a tuplet. Only its events are read now.
    struct Tuplet {
        NoteValueQuantity inner;
        NoteValueQuantity outer;
        std::vector<Event> content;
    };

    struct MultiNoteTremolo {
        NoteValueQuantity outer;
    };

    struct Space {
        std::array<int64_t, 2> duration;
    };

    using SequenceContent = std::variant<Event, Grace, Tuplet, MultiNoteTremolo, Space>;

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

    MNXMetadata mnx;
    GlobalData global;
    std::vector<Part> parts;

    static std::expected<MNX, std::string> load(const std::string &filepath, const std::string &schemaPath);
    std::string dump();
};
