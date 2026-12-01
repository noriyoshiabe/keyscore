#pragma once

#include "Document.h"
#include "Type.h"

#include <map>
#include <memory>
#include <optional>
#include <vector>

// How the events of a voice are written in measures: as which note values, tied to which, and which rests fill the gaps.
// The layout and the MNX writer both write a voice this way.
// See docs/decisions/0031-rhythm-spelling.md.

// A written note or rest.
// A note event that does not fit in one measure or one note value becomes several pieces.
struct SpelledPiece {
    Fraction time;
    NoteValue duration;
    // nullptr for a rest that only fills a gap, which is not in the document.
    // A note event without notes is a rest in the document.
    std::shared_ptr<const NoteEvent> noteEvent;
    // The next piece is of the same note event, and its notes are tied to this one.
    bool tiedToNext = false;
};

// The note values that add up to `length`, the longest first.
std::vector<NoteValue> noteValuesFor(Fraction length);

// The note value `length` is written in, if it is one.
std::optional<NoteValue> singleNoteValue(Fraction length);

// The pieces of the voice in each of the measures 1 to `measureCount`, in order of time.
// Gaps are filled with rests.
// A measure without events is filled only with `fillEmptyMeasures`.
std::map<int, std::vector<SpelledPiece>> spellVoice(const TimeTable &timeTable, const Voice &voice, int measureCount, bool fillEmptyMeasures);
