#pragma once

#include <optional>
#include <string>
#include <vector>
#include <variant>
#include <expected>

struct MNX {
    struct MNXMetadata {
        int version;
    };

    struct Barline {
        std::string type;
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

    struct Clef {
        std::string sign;
        int8_t staffPosition;
    };

    struct PositionedClef {
        Clef clef;
    };

    struct NoteValue {
        std::string base;
        std::optional<uint8_t> dots;
    };

    struct Pitch {
        std::optional<int8_t> alter;
        int8_t octave;
        std::string step;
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

    MNXMetadata mnx;
    GlobalData global;
    std::vector<Part> parts;

    static std::expected<MNX, std::string> load(const std::string &filepath);
    std::string dump();
};
