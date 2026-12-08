#pragma once

#include "Document.h"

#include <string>
#include <vector>

// A tuning and a transposition to give a part, from the presets of docs/tab.md.
struct TuningPreset {
    std::string name;
    // In written pitch, from string 1 down, as `Part::tuning`.
    std::vector<Pitch> tuning;
    int octaveTransposition;
};

// A guitar and a bass are written an octave above how they sound.
inline const TuningPreset GuitarTuning = {
    "Guitar",
    {{0, 5, NoteStep::E}, {0, 4, NoteStep::B}, {0, 4, NoteStep::G}, {0, 4, NoteStep::D}, {0, 3, NoteStep::A}, {0, 3, NoteStep::E}},
    -1,
};

inline const TuningPreset GuitarDropDTuning = {
    "Guitar, drop D",
    {{0, 5, NoteStep::E}, {0, 4, NoteStep::B}, {0, 4, NoteStep::G}, {0, 4, NoteStep::D}, {0, 3, NoteStep::A}, {0, 3, NoteStep::D}},
    -1,
};

inline const TuningPreset Bass4Tuning = {
    "Bass, 4 strings",
    {{0, 3, NoteStep::G}, {0, 3, NoteStep::D}, {0, 2, NoteStep::A}, {0, 2, NoteStep::E}},
    -1,
};

inline const TuningPreset Bass5Tuning = {
    "Bass, 5 strings",
    {{0, 3, NoteStep::G}, {0, 3, NoteStep::D}, {0, 2, NoteStep::A}, {0, 2, NoteStep::E}, {0, 1, NoteStep::B}},
    -1,
};
