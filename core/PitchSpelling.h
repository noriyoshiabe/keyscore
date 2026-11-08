#pragma once

#include "Document.h"

#include <functional>

// The number of semitones from C0.
int semitones(const Pitch &pitch);

// The pitch `semitones` from C0, spelled for a move in `direction`, 1 up or -1 down.
// `alterInEffect` gives the alter that a step in an octave gets without a written accidental.
// The spelling that needs no accidental comes first, then the natural, then a sharp going up or a flat going down.
Pitch spellPitch(int semitones, int direction, const std::function<int(NoteStep, int)> &alterInEffect);

// The pitch of `note` moved by `delta` semitones, spelled for where the note is.
Pitch movedPitch(const Document &document, const Note &note, int delta);
