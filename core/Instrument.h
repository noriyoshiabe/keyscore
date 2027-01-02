#pragma once

#include "Document.h"
#include "Tuning.h"

#include <string>
#include <vector>

// What a new part is made from, and what a part becomes when its instrument changes.
struct Instrument {
    struct Clef {
        ClefSign sign;
        int staffPosition;
    };

    std::string name;
    std::string shortName;
    // The clef at the start of each staff, from the top.
    std::vector<Clef> clefs;
    // Without strings for an instrument that has no tablature.
    TuningPreset tuning;
};

inline const Instrument Guitar = {"Guitar", "Gt.", {{ClefSign::G, -2}}, GuitarTuning};
inline const Instrument GuitarDropD = {"Guitar", "Gt.", {{ClefSign::G, -2}}, GuitarDropDTuning};
inline const Instrument Bass4 = {"Bass", "Ba.", {{ClefSign::F, 2}}, Bass4Tuning};
inline const Instrument Bass5 = {"Bass", "Ba.", {{ClefSign::F, 2}}, Bass5Tuning};
inline const Instrument Vocals = {"Vocals", "Vo.", {{ClefSign::G, -2}}, {}};
inline const Instrument Keyboard = {"Keyboard", "Key.", {{ClefSign::G, -2}, {ClefSign::F, 2}}, {}};
