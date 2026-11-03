# 0007. Resolve the context on demand with `ContextResolver`

Status: accepted.
The octave rule is superseded by 0010.
Date: 2026-10-29.

## Context

The layout needs the clef in effect to place a note on the staff.
Input needs the clef and the notes before the cursor to choose an octave and an alter.
The layout assumed a treble clef, and input always used octave 4.

## Decision

- `ContextResolver` answers what is in effect at a time on a staff: the clef, the key signature, the time signature and the accidentals.
  It also chooses the octave for a new note.
- It reads the document on each call and stores nothing.
- "At a time" includes a change at that time.
- With no clef, the staff has a treble clef.
  With no key signature, the key has no sharps or flats.
- An accidental holds for notes of the same step and octave on the same staff, in any voice, until the next barline.
  Without one, the key signature decides.
  Ties across a barline are not handled yet.
- A staff position follows MNX: 0 is the middle line, and each line or space is 1.
  It is the clef position plus the diatonic distance from the clef pitch (G4, F3 or C4).
  The alter does not change it.
- The octave of a new note is the one nearest to the first note of the event before it in the voice.
  Without one, it is the one nearest to the middle line of the clef.
  Seven steps make an octave, an odd number, so there is never a tie.

## Alternatives

- Store the context in the model, for example a clef pointer in each event.
  Every clef change would have to update the events after it, and the stored values could go stale.
- Compute the context once per layout pass and keep it in `LayoutPlan`.
  This is faster, but input would need its own copy.
  A cache can be added later behind the same methods, when measure layouts are cached (roadmap step 6).
- Choose the octave from the clef only.
  It is simpler, but a scale that crosses the middle line would jump by an octave.

## Consequences

- The layout and input use the same rules.
- Each call scans the changes and the events of the measure.
  This is fast enough for one measure, but a large score may need a cache.
- The input rules, such as the octave choice, may change after the input design review.
