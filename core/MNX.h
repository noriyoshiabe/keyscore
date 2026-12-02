#pragma once

#include <array>
#include <cstdint>
#include <expected>
#include <filesystem>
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
        // From 1. The first staff when not given.
        std::optional<int> staff;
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

    // Keyscore reads only a tie to another note, and not `lv` or `side`.
    struct Tie {
        std::optional<std::string> target;
    };

    struct Note {
        std::optional<std::string> id;
        Pitch pitch;
        std::optional<std::vector<Tie>> ties;
    };

    struct Rest {};

    // Keyscore reads only the event that a slur ends on, and not `startNote`, `endNote` or `side`.
    struct Slur {
        std::string target;
    };

    struct Event {
        std::optional<std::string> id;
        NoteValue duration;
        std::optional<std::vector<Note>> notes;
        std::optional<Rest> rest;
        std::optional<std::vector<Slur>> slurs;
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

    // A rest for the whole measure, whatever its length.
    // Keyscore reads the measure as empty, and the layout draws the rest.
    struct FullMeasureRest {};

    struct Sequence {
        std::vector<SequenceContent> content;
        std::optional<FullMeasureRest> fullMeasure;
        // From 1. The first staff when not given.
        std::optional<int> staff;
    };

    struct PartMeasure {
        std::optional<std::vector<PositionedClef>> clefs;
        std::vector<Sequence> sequences;
    };

    struct Part {
        // One when not given.
        std::optional<int> staves;
        std::vector<PartMeasure> measures;
    };

    MNXMetadata mnx;
    GlobalData global;
    std::vector<Part> parts;

    static std::expected<MNX, std::string> load(const std::filesystem::path &filepath, const std::filesystem::path &schemaPath);
    std::string dump() const;
    std::expected<void, std::string> save(const std::filesystem::path &filepath) const;
};
