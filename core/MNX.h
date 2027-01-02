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

    // MNX says that a missing `fret` follows from the string, the pitch and the string config.
    struct NoteTab {
        int string;
        std::optional<int> fret;
    };

    struct Note {
        std::optional<std::string> id;
        // The sounding pitch, which a transposition of the part makes differ from the written one.
        Pitch pitch;
        std::optional<std::vector<Tie>> ties;
        std::optional<NoteTab> tab;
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
        // Whether the event has the notes of a drum kit, which Keyscore skips.
        bool kitNotes = false;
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

    // Content of a type that Keyscore does not know, such as from a newer MNX. How long it takes is not known.
    struct UnknownContent {
        std::string type;
    };

    using SequenceContent = std::variant<Event, Grace, Tuplet, MultiNoteTremolo, Space, UnknownContent>;

    // A rest for the whole measure, whatever its length.
    // Keyscore reads the measure as empty, and the layout draws the rest.
    struct FullMeasureRest {};

    struct Sequence {
        std::vector<SequenceContent> content;
        std::optional<FullMeasureRest> fullMeasure;
        // From 1. The first staff when not given.
        std::optional<int> staff;
    };

    // The sounding pitch of each string, from string 1 down.
    // MNX wraps each pitch in a string info object, which has nothing else yet.
    struct StringConfig {
        std::vector<Pitch> strings;
    };

    struct PositionedStringConfig {
        StringConfig config;
        std::optional<RhythmicPosition> position;
    };

    struct PartMeasure {
        std::optional<std::vector<PositionedClef>> clefs;
        std::optional<std::vector<PositionedStringConfig>> stringConfigs;
        std::vector<Sequence> sequences;
    };

    // Keyscore does not read `keyFifthsFlipAt` or `prefersWrittenPitches`.
    struct Interval {
        int halfSteps;
        int staffDistance;
    };

    // The interval from the sounding pitch to the written pitch.
    struct PartTransposition {
        Interval interval;
    };

    struct Part {
        std::optional<std::string> name;
        std::optional<std::string> shortName;
        // One when not given.
        std::optional<int> staves;
        std::optional<PartTransposition> transposition;
        // The vendor data `"_x": {"keyscore": {"staffNotations": [...]}}`, one for each staff.
        // MNX cannot say how a staff is drawn. See docs/decisions/0049-tab-as-staff-notation.md.
        std::optional<std::vector<std::string>> staffNotations;
        std::vector<PartMeasure> measures;
    };

    MNXMetadata mnx;
    GlobalData global;
    std::vector<Part> parts;

    // Reads a file without validating it against the MNX schema, so that a file with a property that Keyscore does not know still opens.
    // The tests validate the files that Keyscore saves. See docs/decisions/0063-read-mnx-leniently.md.
    static std::expected<MNX, std::string> load(const std::filesystem::path &filepath);
    std::string dump() const;
    std::expected<void, std::string> save(const std::filesystem::path &filepath) const;
};
