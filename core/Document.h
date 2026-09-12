#pragma once

#include <memory>
#include <variant>
#include <map>
#include <vector>
#include <expected>

#include "Type.h"
#include "Util.h"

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
    C, F, G,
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
    A, B, C, D, E, F, G,
};

struct Voice;
struct Part;
struct NoteEvent;

struct TimeSignature {
    Fraction time;
    int16_t count;
    int16_t unit;
};

struct Barline {
    Fraction time;
    BarlineType barline;
};

struct TimeTable {
    std::map<Fraction, std::unique_ptr<TimeSignature>> timeSignatures;
    Fraction timeForMeasure(int measure);
};

struct ClefEvent {
    Fraction time;
    ClefSign sign;
    int staffPosition;
    Part *parent = nullptr;
};

using MeasureEvent = std::variant<ClefEvent>;

struct NoteValue {
    Fraction time;
    NoteValueBase base;
    int dots;
};

struct Pitch {
    int16_t alter;
    int16_t octave;
    NoteStep step;
};

struct Note {
    Pitch pitch;
    NoteEvent *parent = nullptr;
};

struct NoteEvent {
    Fraction time;
    NoteValue duration;
    std::vector<std::unique_ptr<Note>> notes;
    Voice *parent = nullptr;
};

using VoiceEvent = std::variant<NoteEvent>;

struct Voice {
    std::multimap<Fraction, std::unique_ptr<VoiceEvent>> events;
};

struct Part {
    std::multimap<Fraction, std::unique_ptr<MeasureEvent>> measureEvents;
    std::vector<std::unique_ptr<Voice>> voices;
};

class Document {
public:
    class Observer {
    public:
        virtual ~Observer() = default;
        virtual void update(Document &document) = 0;
    };

    TimeTable timeTable;
    std::map<Fraction, std::unique_ptr<Barline>> barlines;
    std::vector<std::unique_ptr<Part>> parts;

    static std::expected<Document, std::string> fromFile(const std::string &filepath);

    void addObserver(std::shared_ptr<Observer> observer);
    void notify();

private:
    std::vector<std::weak_ptr<Observer>> observers;
};

template <>
struct std::formatter<BarlineType> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto e, std::format_context &ctx) const {
#define CASE(v) case BarlineType::v: return std::format_to(ctx.out(), "{}", #v)
        switch (e) {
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
    }
};

template <>
struct std::formatter<ClefSign> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto e, std::format_context &ctx) const {
#define CASE(v) case ClefSign::v: return std::format_to(ctx.out(), "{}", #v)
        switch (e) {
            CASE(C);
            CASE(F);
            CASE(G);
        }
#undef CASE
    }
};

template <>
struct std::formatter<NoteValueBase> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto e, std::format_context &ctx) const {
#define CASE(v) case NoteValueBase::v: return std::format_to(ctx.out(), "{}", #v)
        switch (e) {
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
    }
};

template <>
struct std::formatter<NoteStep> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto e, std::format_context &ctx) const {
#define CASE(v) case NoteStep::v: return std::format_to(ctx.out(), "{}", #v)
        switch (e) {
            CASE(A);
            CASE(B);
            CASE(C);
            CASE(D);
            CASE(E);
            CASE(F);
            CASE(G);
        }
#undef CASE
    }
};

template <>
struct std::formatter<TimeSignature> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &timeSignature, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        b.appendln("time: {}", timeSignature.time);
        b.appendln("count: {}", timeSignature.count);
        b.appendln("unit: {}", timeSignature.unit);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<Barline> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &barline, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        b.appendln("time: {}", barline.time);
        b.appendln("barline: {}", barline.barline);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<TimeTable> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &globalData, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        b.appendln("timeSignatures:");
        b.indent([&]() {
            for (auto &[time, timeSignature] : globalData.timeSignatures) {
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
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &clefEvent, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        b.appendln("type: ClefEvent");
        b.appendln("time: {}", clefEvent.time);
        b.appendln("sign: {}", clefEvent.sign);
        b.appendln("staffPosition: {}", clefEvent.staffPosition);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<MeasureEvent> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &measureEvent, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        std::visit(util::overloaded {
            [&](const ClefEvent &e) {
                b.appendln("{}", e);
            },
        }, measureEvent);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<NoteValue> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &noteValue, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        b.appendln("time: {}", noteValue.time);
        b.appendln("base: {}", noteValue.base);
        b.appendln("dots: {}", noteValue.dots);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<Pitch> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &pitch, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        b.appendln("alter: {}", pitch.alter);
        b.appendln("octave: {}", pitch.octave);
        b.appendln("step: {}", pitch.step);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<Note> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &note, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        b.appendln("pitch:");
        b.indent([&]() {
            b.appendln("{}", note.pitch);
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<NoteEvent> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &noteEvent, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        b.appendln("type: NoteEvent");
        b.appendln("time: {}", noteEvent.time);
        b.appendln("duration:");
        b.indent([&]() {
            b.appendln("{}", noteEvent.duration);
        });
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
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &voiceEvent, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        std::visit(util::overloaded {
            [&](const NoteEvent &e) {
                b.appendln("{}", e);
            },
        }, voiceEvent);
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<Voice> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &voice, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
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
struct std::formatter<Part> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &part, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        b.appendln("measureEvents:");
        b.indent([&]() {
            for (auto &[time, measureEvent] : part.measureEvents) {
                b.appendln("{}:", time);
                b.indent([&]() {
                    b.appendln("{}", *measureEvent);
                });
            }
        });
        b.appendln("voices:");
        b.indent([&]() {
            for (auto &voice : part.voices) {
                b.list([&]() {
                    b.appendln("{}", *voice);
                });
            }
        });
        return std::format_to(ctx.out(), "{}", b.str());
    }
};

template <>
struct std::formatter<Document> {
    constexpr auto parse(std::format_parse_context &ctx) {
        return ctx.begin();
    }
    auto format(const auto &document, std::format_context &ctx) const {
        auto b = util::indent_string_builder();
        b.appendln("document:");
        b.indent([&]() {
            b.appendln("timeTable:");
            b.indent([&]() {
                b.appendln("{}", document.timeTable);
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
