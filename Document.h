#pragma once

#include <memory>
#include <vector>
#include <expected>

struct Event;
struct Sequence;
struct Part;
struct PartMeasure;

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

struct TimeSignature {
    int16_t count;
    int16_t unit;
};

struct MeasureGlobal {
    BarlineType barline;
    TimeSignature time;

    int index;
    MeasureGlobal *prev = nullptr;
    MeasureGlobal *next = nullptr;
};

struct GlobalData {
    std::vector<std::unique_ptr<MeasureGlobal>> measures;
};

enum class ClefSign {
    C, F, G,
};

struct Clef {
    ClefSign sign;
    int staffPosition;
};

struct PositionedClef {
    int index;
    Clef clef;
    std::array<int16_t, 2> position = {0, 0};
    PartMeasure *parent = nullptr;
};

constexpr int TPQN = 1024;

enum class NoteValueBase : int {
    _128th       = TPQN >> 5,
    _64th        = TPQN >> 4,
    _32nd        = TPQN >> 3,
    _16th        = TPQN >> 2,
    eighth       = TPQN >> 1,
    quarter      = TPQN,
    half         = TPQN << 1,
    whole        = TPQN << 2,
    breve        = TPQN << 3,
    longa        = TPQN << 4,
    maxima       = TPQN << 5,
    duplexMaxima = TPQN << 6,
};

struct NoteValue {
    NoteValueBase base;
    int dots;
};

enum class NoteStep {
    A, B, C, D, E, F, G,
};

struct Pitch {
    int16_t alter;
    int16_t octave;
    NoteStep step;
};

struct Note {
    Pitch pitch;
    int index;
    Event *parent = nullptr;
};

struct SequenceContent {
    int index;
    SequenceContent *prev = nullptr;
    SequenceContent *next = nullptr;
    Sequence *parent = nullptr;
    virtual ~SequenceContent() = default;
};

struct Event : public SequenceContent {
    NoteValue duration;
    std::vector<std::unique_ptr<Note>> notes;
};

struct Sequence {
    std::vector<std::unique_ptr<SequenceContent>> content;
    int index;
    PartMeasure *parent = nullptr;
};

struct PartMeasure {
    std::vector<std::unique_ptr<PositionedClef>> clefs;
    std::vector<std::unique_ptr<Sequence>> sequences;

    MeasureGlobal *globaMeasurel = nullptr; 

    int index;
    PartMeasure *prev = nullptr;
    PartMeasure *next = nullptr;
    Part* parent = nullptr;
};

struct Part {
    std::vector<std::unique_ptr<PartMeasure>> measures;

    int index;
    Part *prev = nullptr;
    Part *next = nullptr;
};

class Document {
public:
    GlobalData global;
    std::vector<std::unique_ptr<Part>> parts;

    std::string description();
    static std::expected<Document, std::string> fromFile(const std::string &filepath);
};
