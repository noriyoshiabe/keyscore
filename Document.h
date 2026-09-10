#pragma once

#include <memory>
#include <variant>
#include <map>
#include <vector>
#include <expected>
#include <format>

#include "Type.h"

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

struct GlobalData {
    std::map<Fraction, std::unique_ptr<TimeSignature>> timeSignatures;
    std::map<Fraction, std::unique_ptr<Barline>> barlines;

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
    GlobalData global;
    std::vector<std::unique_ptr<Part>> parts;

    std::string description();
    static std::expected<Document, std::string> fromFile(const std::string &filepath);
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
