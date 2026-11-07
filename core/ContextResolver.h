#pragma once

#include "Document.h"
#include "Type.h"

#include <memory>

// Answers what is in effect at a time on a staff.
// It reads the document each time and keeps nothing, so it is never out of date.
// "At a time" includes a change that starts at that time.
class ContextResolver {
public:
    explicit ContextResolver(const Document &document);

    // A treble clef when the staff has no clef at or before `time`.
    ClefEvent clefAt(const Staff &staff, Fraction time) const;
    // C major, with ID::zero(), when there is no key signature at or before `time`.
    KeySignature keySignatureAt(Fraction time) const;
    // 0 when there is no key signature at or before `time`.
    int fifthsAt(Fraction time) const;
    // The fifths in effect just before `time`, so a key change at `time` is not included.
    // 0 when there is no key signature before `time`.
    int fifthsBefore(Fraction time) const;
    // nullptr when there is no time signature at or before `time`.
    std::shared_ptr<const TimeSignature> timeSignatureAt(Fraction time) const;

    // The alter that a note of `step` and `octave` gets at `time` without a written accidental.
    int alterAt(const Staff &staff, Fraction time, NoteStep step, int octave) const;
    // 0 is the middle line, and each step up or down the staff is 1, as in MNX.
    int staffPosition(const Staff &staff, Fraction time, const Pitch &pitch) const;
    // The octave for a new note of `step` at `time`, nearest to the note before it in `voice`.
    int octaveFor(const Voice &voice, Fraction time, NoteStep step) const;

private:
    const Document &document;
};
