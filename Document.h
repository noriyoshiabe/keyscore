#pragma once

#include <memory>
#include <variant>
#include <map>
#include <vector>
#include <expected>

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
