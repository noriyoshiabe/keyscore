#pragma once

#include "Document.h"
#include "LayoutPlan.h"
#include "Type.h"

#include <vector>

// The beams that a note of this value has: 1 for an eighth, 2 for a 16th, and none for a quarter or longer.
int beamCount(NoteValueBase base);

// Joins the notes of a voice in one measure with beams that show the beats, by setting `beamsToNext` and `hookForward`.
// `notes` are in order of time.
// See docs/decisions/0070-beams-by-the-beats.md.
void joinWithBeams(std::vector<NotePlan> &notes, const Voice &voice, const TimeSignature &timeSignature, Fraction measureStart);
