#pragma once

#include "Document.h"

#include <functional>

// C0 to B8 is wider than the range of any instrument.
constexpr int MinOctave = 0;
constexpr int MaxOctave = 8;

// The unit that Up and Down move entered notes by: a semitone, or an octave with Ctrl.
enum class PitchStep {
    Semitone,
    Octave,
};

// The number of semitones from C0.
int semitones(const Pitch &pitch);

// The pitch `semitones` from C0, spelled for a move in `direction`, 1 up or -1 down.
// `alterInEffect` gives the alter that a step in an octave gets without a written accidental.
// The spelling that needs no accidental comes first, then the natural, then a sharp going up or a flat going down.
Pitch spellPitch(int semitones, int direction, const std::function<int(NoteStep, int)> &alterInEffect);

// The pitch of `note` moved by `delta` steps.
// A semitone move spells the pitch for where the note is, and an octave move keeps the spelling, within MinOctave and MaxOctave.
Pitch movedPitch(const Document &document, const Note &note, int delta, PitchStep step);
