#pragma once

#include "Document.h"
#include "Type.h"

#include <functional>

// C0 to B8 is wider than the range of any instrument.
constexpr int MinOctave = 0;
constexpr int MaxOctave = 8;

// The unit that Up and Down move entered notes by: a semitone, or an octave with Ctrl.
enum class PitchStep {
    Semitone,
    Octave,
};

// How the keys that change the spelling of entered notes write them.
enum class Spelling {
    // With the next letter name above, such as C sharp as D flat.
    LetterAbove,
    // With the next letter name below, such as D flat as C sharp.
    LetterBelow,
    // By usualPitch.
    Usual,
};

// The number of semitones from C0.
int semitones(const Pitch &pitch);

// The pitch `semitones` from C0, spelled for a move in `direction`, 1 up or -1 down.
// `alterInEffect` gives the alter that a step in an octave gets without a written accidental, and `keyAlter` the one of the key signature alone.
// The spelling that needs no accidental comes first, then the natural, then a sharp going up or a flat going down.
// Of two that need none, the one of an accidental before it in the measure comes first.
Pitch spellPitch(int semitones, int direction, const std::function<int(NoteStep, int)> &alterInEffect, const std::function<int(NoteStep)> &keyAlter);

// The pitch `semitones` from C0, spelled for a note entered on `staff` at `time`, by "Spelling" in docs/input.md.
Pitch usualPitch(const Document &document, const Staff &staff, Fraction time, int semitones);

// The pitch that `tab` plays on the part of `staff`, spelled by usualPitch.
Pitch fretPitch(const Document &document, const Staff &staff, Fraction time, TabPosition tab);

// The pitch of `note` moved by `delta` steps.
// A semitone move spells the pitch for where the note is, and an octave move keeps the spelling, within MinOctave and MaxOctave.
Pitch movedPitch(const Document &document, const Note &note, int delta, PitchStep step);

// The pitch of `note` in another spelling, which sounds the same.
// It stays as it is when the letter name would need more than a double flat or a double sharp.
Pitch respelledPitch(const Document &document, const Note &note, Spelling spelling);
