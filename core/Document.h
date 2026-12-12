#pragma once

#include "ParseWarning.h"
#include "Type.h"
#include "Util.h"

#include <cstdint>
#include <expected>
#include <filesystem>
#include <format>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

enum class BarlineType {
    dashed,
    dotted,
    _double,
    final,
    heavy,
    heavyHeavy,
    heavyLight,
    noBarline,
    regular,
    _short,
    tick,
};

enum class ClefSign {
    C,
    F,
    G,
    P,
};

enum class NoteValueBase {
    _128th,
    _64th,
    _32nd,
    _16th,
    eighth,
    quarter,
    half,
    whole,
    breve,
    longa,
    maxima,
    duplexMaxima,
};

enum class NoteStep {
    A,
    B,
    C,
    D,
    E,
    F,
    G,
};

struct Voice;
struct Staff;
struct Part;
struct NoteEvent;

struct TimeSignature {
    ID id;
    Fraction time;
    int16_t count;
    int16_t unit;
};

struct KeySignature {
    ID id;
    Fraction time;
    // The number of sharps when positive, and of flats when negative.
    int16_t fifths;
};

struct Barline {
    ID id;
    Fraction time;
    BarlineType barline;
};

struct TimeTable {
    std::map<Fraction, std::shared_ptr<TimeSignature>> timeSignatures;
    Fraction timeForMeasure(int measure) const;
    int measureForTime(Fraction time) const;
    Fraction timeInMeasure(Fraction time) const;
    // The number of measures that reach `time`: the measure where it falls, or the one before when it is at a barline.
    int measuresUntil(Fraction time) const;
};

struct ClefEvent {
    ID id;
    Fraction time;
    ClefSign sign;
    int staffPosition;
    std::weak_ptr<Staff> parent;
};

struct NoteValue {
    Fraction time;
    NoteValueBase base;
    int dots;
};

struct Pitch {
    int16_t alter;
    int16_t octave;
    NoteStep step;

    bool operator==(const Pitch &other) const = default;
};

// The highest fret that Keyscore writes. See docs/tab.md.
constexpr int MaxFret = 24;

// Where a note is played on a fretted instrument.
struct TabPosition {
    // From 1, the highest string, as in MNX.
    int string;
    int fret;

    bool operator==(const TabPosition &other) const = default;
};

struct Note {
    ID id;
    Pitch pitch;
    // Tied to the note of the same pitch in the next note event of the voice.
    bool tied = false;
    // None when the note is not on a tab staff, or no string of the tuning can play it.
    std::optional<TabPosition> tab;
    std::weak_ptr<NoteEvent> parent;
};

struct VoiceEvent : public util::typecast {
    ID id;
    Fraction time;
    // How long the event sounds. How it is written, in note values and ties, is decided by RhythmSpelling.
    // In a tuplet this is the real duration, such as 1/12 for an eighth of a triplet.
    Fraction duration;
    std::weak_ptr<Voice> parent;

    virtual ~VoiceEvent() = default;
};

struct NoteEvent : public VoiceEvent {
    std::vector<std::shared_ptr<Note>> notes;
};

// A slur from one note event to a later one of the same voice.
// The events are named by their IDs, so that slurs need no change when the events move.
struct Slur {
    ID id;
    ID start;
    ID end;
    std::weak_ptr<Voice> parent;
};

// `actual` notes in the time of `normal`, as 3 in 2 for a triplet.
struct TupletRatio {
    int actual;
    int normal;

    bool operator==(const TupletRatio &other) const = default;
};

// A tuplet: the events in [time, time + duration) of the voice play `actual` notes in the time of `normal`, as 3 in 2.
// The events keep their real durations, such as 1/12 for an eighth of a triplet.
// See docs/decisions/0011-tuplet-groups.md.
struct TupletGroup {
    ID id;
    Fraction time;
    Fraction duration;
    int actual;
    int normal;
    std::weak_ptr<Voice> parent;

    Fraction end() const { return time + duration; }
};

struct Voice {
    ID id;
    std::multimap<Fraction, std::shared_ptr<VoiceEvent>> events;
    std::map<Fraction, std::shared_ptr<TupletGroup>> tuplets;
    std::vector<std::shared_ptr<Slur>> slurs;
    std::weak_ptr<Staff> parent;

    // The tuplet that `time` is in, from its start up to its end, or nullptr.
    std::shared_ptr<TupletGroup> tupletAt(Fraction time) const;
};

// Every staff has this many voices, numbered from 1, empty or not.
// See docs/decisions/0026-four-voices-per-staff.md.
constexpr int VoiceCount = 4;

// What a staff draws: a five-line staff, a tab staff, or both, one under the other, from the same voices.
// See docs/decisions/0049-tab-as-staff-notation.md.
enum class StaffNotation {
    Standard,
    Tab,
    Both,
};

struct Staff {
    ID id;
    StaffNotation notation = StaffNotation::Standard;
    std::map<Fraction, std::shared_ptr<ClefEvent>> clefEvents;
    std::vector<std::shared_ptr<Voice>> voices;
    std::weak_ptr<Part> parent;
};

struct Part {
    ID id;
    // The written pitch of each string, from string 1, the highest, down.
    // Empty when the part has no tablature.
    std::vector<Pitch> tuning;
    // How many octaves the part sounds above its written pitch, such as -1 for a guitar.
    int octaveTransposition = 0;
    std::vector<std::shared_ptr<Staff>> staffs;
};

// One row of a staff: the five-line staff or the tab staff.
enum class StaffRow {
    Standard,
    Tab,
};

// The rows that `staff` draws, from the top.
// A part without a tuning has no strings for a tab staff, so its staves draw a five-line staff whatever their notation.
std::vector<StaffRow> rowsOf(const Staff &staff);

// The range of time [begin, end) that a change affects.
// No `end` means the range reaches the end of the piece.
struct ChangeSet {
    Fraction begin;
    std::optional<Fraction> end;

    ChangeSet operator|(const ChangeSet &other) const;
    bool operator==(const ChangeSet &other) const = default;
};

struct ParsedDocument;

// The mutation methods only record the ChangeSet. Call `notify` once after all of them to send it.
class Document {
public:
    class Observer {
    public:
        virtual ~Observer() = default;
        virtual void update(Document &document, const ChangeSet &changes) = 0;
    };

    TimeTable timeTable;
    std::map<Fraction, std::shared_ptr<KeySignature>> keySignatures;
    std::map<Fraction, std::shared_ptr<Barline>> barlines;
    std::vector<std::shared_ptr<Part>> parts;

    static Document newDocument();
    static std::expected<ParsedDocument, std::string> fromFile(const std::filesystem::path &filepath);
    std::expected<void, std::string> save(const std::filesystem::path &filepath) const;

    void setTimeSignature(std::shared_ptr<TimeSignature> timeSignature);
    void setKeySignature(std::shared_ptr<KeySignature> keySignature);
    void setBarline(std::shared_ptr<Barline> barline);
    // These do nothing when there is none at `time`.
    void removeTimeSignature(Fraction time);
    void removeKeySignature(Fraction time);
    void removeBarline(Fraction time);
    // The piece has at least this many measures, even when they are empty.
    // See docs/decisions/0034-number-of-measures.md.
    void setMinimumMeasureCount(int count);
    void addPart(std::shared_ptr<Part> part);
    // Gives the staff its VoiceCount voices.
    void addStaff(std::shared_ptr<Part> part, std::shared_ptr<Staff> staff);
    void setTuning(std::shared_ptr<Part> part, std::vector<Pitch> tuning);
    void setOctaveTransposition(std::shared_ptr<Part> part, int octaves);
    void setNotation(std::shared_ptr<Staff> staff, StaffNotation notation);
    void setClef(std::shared_ptr<Staff> staff, std::shared_ptr<ClefEvent> clefEvent);
    void removeClef(std::shared_ptr<Staff> staff, Fraction time);
    void insertEvent(std::shared_ptr<Voice> voice, std::shared_ptr<VoiceEvent> event);
    void removeEvent(std::shared_ptr<VoiceEvent> event);
    // Moves the events and the tuplets of the voice at or after `from`.
    void shiftEvents(std::shared_ptr<Voice> voice, Fraction from, Fraction duration);
    void addNote(std::shared_ptr<NoteEvent> noteEvent, std::shared_ptr<Note> note);
    void removeNote(std::shared_ptr<Note> note);
    void setPitch(std::shared_ptr<Note> note, Pitch pitch);
    void setTab(std::shared_ptr<Note> note, std::optional<TabPosition> tab);
    // Does not move the later events. Use shiftEvents to make room first.
    void setDuration(std::shared_ptr<VoiceEvent> event, Fraction duration);
    void setTied(std::shared_ptr<Note> note, bool tied);
    void addSlur(std::shared_ptr<Voice> voice, std::shared_ptr<Slur> slur);
    void removeSlur(std::shared_ptr<Slur> slur);
    void addTuplet(std::shared_ptr<Voice> voice, std::shared_ptr<TupletGroup> tuplet);
    void removeTuplet(std::shared_ptr<TupletGroup> tuplet);
    void setSlurStart(std::shared_ptr<Slur> slur, ID start);
    void setSlurEnd(std::shared_ptr<Slur> slur, ID end);

    void addObserver(std::shared_ptr<Observer> observer);
    void notify();

    int minimumMeasureCount() const { return minimumMeasures; }
    // The minimum, or more when the events or clefs reach further.
    int measureCount() const;

private:
    std::vector<std::weak_ptr<Observer>> observers;
    std::optional<ChangeSet> changes;
    int minimumMeasures = 1;

    void recordChange(const ChangeSet &change);
    void recordSlurChange(const Slur &slur);
};

// A document read from a file, with what was skipped in it.
struct ParsedDocument {
    Document document;
    std::vector<ParseWarning> warnings;
};

template <>
struct std::formatter<BarlineType> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const BarlineType barlineType, std::format_context &ctx) const
    {
#define CASE(v) case BarlineType::v: return std::format_to(ctx.out(), "{}", #v)
        switch (barlineType) {
            CASE(dashed);
            CASE(dotted);
            CASE(_double);
            CASE(final);
            CASE(heavy);
            CASE(heavyHeavy);
            CASE(heavyLight);
            CASE(noBarline);
            CASE(regular);
            CASE(_short);
            CASE(tick);
        }
#undef CASE
        throw std::logic_error("Unknown BarlineType");
    }
};

template <>
struct std::formatter<ClefSign> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const ClefSign clefSign, std::format_context &ctx) const
    {
#define CASE(v) case ClefSign::v: return std::format_to(ctx.out(), "{}", #v)
        switch (clefSign) {
            CASE(C);
            CASE(F);
            CASE(G);
            CASE(P);
        }
#undef CASE
        throw std::logic_error("Unknown ClefSign");
    }
};

template <>
struct std::formatter<StaffNotation> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const StaffNotation notation, std::format_context &ctx) const
    {
#define CASE(v) case StaffNotation::v: return std::format_to(ctx.out(), "{}", #v)
        switch (notation) {
            CASE(Standard);
            CASE(Tab);
            CASE(Both);
        }
#undef CASE
        throw std::logic_error("Unknown StaffNotation");
    }
};

template <>
struct std::formatter<NoteValueBase> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const NoteValueBase noteValueBase, std::format_context &ctx) const
    {
#define CASE(v) case NoteValueBase::v: return std::format_to(ctx.out(), "{}", #v)
        switch (noteValueBase) {
            CASE(_128th);
            CASE(_64th);
            CASE(_32nd);
            CASE(_16th);
            CASE(eighth);
            CASE(quarter);
            CASE(half);
            CASE(whole);
            CASE(breve);
            CASE(longa);
            CASE(maxima);
            CASE(duplexMaxima);
        }
#undef CASE
        throw std::logic_error("Unknown NoteValueBase");
    }
};

template <>
struct std::formatter<NoteStep> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const NoteStep noteStep, std::format_context &ctx) const
    {
#define CASE(v) case NoteStep::v: return std::format_to(ctx.out(), "{}", #v)
        switch (noteStep) {
            CASE(A);
            CASE(B);
            CASE(C);
            CASE(D);
            CASE(E);
            CASE(F);
            CASE(G);
        }
#undef CASE
        throw std::logic_error("Unknown NoteStep");
    }
};

template <>
struct std::formatter<TimeSignature> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const TimeSignature &timeSignature, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("id: {}", timeSignature.id);
        b.appendln("time: {}", timeSignature.time);
        b.appendln("count: {}", timeSignature.count);
        b.appendln("unit: {}", timeSignature.unit);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<KeySignature> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const KeySignature &keySignature, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("id: {}", keySignature.id);
        b.appendln("time: {}", keySignature.time);
        b.appendln("fifths: {}", keySignature.fifths);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<Barline> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const Barline &barline, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("id: {}", barline.id);
        b.appendln("time: {}", barline.time);
        b.appendln("barline: {}", barline.barline);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<TimeTable> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const TimeTable &timeTable, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("timeSignatures:");
        b.indent([&]() {
            for (auto &[time, timeSignature] : timeTable.timeSignatures) {
                b.appendln("{}:", time);
                b.indent([&]() {
                    b.appendln("{}", *timeSignature);
                });
            }
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<ClefEvent> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const ClefEvent &clefEvent, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("id: {}", clefEvent.id);
        b.appendln("type: ClefEvent");
        b.appendln("time: {}", clefEvent.time);
        b.appendln("sign: {}", clefEvent.sign);
        b.appendln("staffPosition: {}", clefEvent.staffPosition);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<NoteValue> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const NoteValue &noteValue, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("time: {}", noteValue.time);
        b.appendln("base: {}", noteValue.base);
        b.appendln("dots: {}", noteValue.dots);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<Pitch> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const Pitch &pitch, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("alter: {}", pitch.alter);
        b.appendln("octave: {}", pitch.octave);
        b.appendln("step: {}", pitch.step);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<Note> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const Note &note, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("id: {}", note.id);
        b.appendln("pitch:");
        b.indent([&]() {
            b.appendln("{}", note.pitch);
        });
        b.appendln("tied: {}", note.tied);
        if (note.tab) {
            b.appendln("tab: {} {}", note.tab->string, note.tab->fret);
        }
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<NoteEvent> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const NoteEvent &noteEvent, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("id: {}", noteEvent.id);
        b.appendln("type: NoteEvent");
        b.appendln("time: {}", noteEvent.time);
        b.appendln("duration: {}", noteEvent.duration);
        b.appendln("notes:");
        b.indent([&]() {
            for (auto &note : noteEvent.notes) {
                b.list([&]() {
                    b.appendln("{}", *note);
                });
            }
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<VoiceEvent> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const VoiceEvent &voiceEvent, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        if (voiceEvent.is<NoteEvent>())
            b.appendln("{}", voiceEvent.as<NoteEvent>());
        else
            throw std::runtime_error("Unknown VoiceEvent");
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<Voice> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const Voice &voice, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("id: {}", voice.id);
        b.appendln("events:");
        b.indent([&]() {
            for (auto &[time, voiceEvent] : voice.events) {
                b.appendln("{}:", time);
                b.indent([&]() {
                    b.appendln("{}", *voiceEvent);
                });
            }
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<Staff> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const Staff &staff, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("id: {}", staff.id);
        b.appendln("notation: {}", staff.notation);
        b.appendln("clefs:");
        b.indent([&]() {
            for (auto &[time, clefEvent] : staff.clefEvents) {
                b.appendln("{}:", time);
                b.indent([&]() {
                    b.appendln("{}", *clefEvent);
                });
            }
        });
        b.appendln("voices:");
        b.indent([&]() {
            for (auto &voice : staff.voices) {
                b.list([&]() {
                    b.appendln("{}", *voice);
                });
            }
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<Part> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const Part &part, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("id: {}", part.id);
        b.appendln("tuning:");
        b.indent([&]() {
            for (auto &pitch : part.tuning) {
                b.list([&]() {
                    b.appendln("{}", pitch);
                });
            }
        });
        b.appendln("octaveTransposition: {}", part.octaveTransposition);
        b.appendln("staffs:");
        b.indent([&]() {
            for (auto &staff : part.staffs) {
                b.list([&]() {
                    b.appendln("{}", *staff);
                });
            }
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<Document> {
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin();
    }
    auto format(const Document &document, std::format_context &ctx) const
    {
        auto b = util::indent_string_builder();
        b.appendln("document:");
        b.indent([&]() {
            b.appendln("timeTable:");
            b.indent([&]() {
                b.appendln("{}", document.timeTable);
            });
            b.appendln("keySignatures:");
            b.indent([&]() {
                for (auto &[time, keySignature] : document.keySignatures) {
                    b.appendln("{}:", time);
                    b.indent([&]() {
                        b.appendln("{}", *keySignature);
                    });
                }
            });
            b.appendln("barlines:");
            b.indent([&]() {
                for (auto &[time, barline] : document.barlines) {
                    b.appendln("{}:", time);
                    b.indent([&]() {
                        b.appendln("{}", *barline);
                    });
                }
            });
            b.appendln("parts:");
            b.indent([&]() {
                for (auto &part : document.parts) {
                    b.list([&]() {
                        b.appendln("{}", *part);
                    });
                }
            });
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};
