# 0024. Store a tie as a flag on the note it starts from

Status: accepted.
Partly superseded by 0037: notes tied in every note are one event, and `Note::tied` is only for the other ties.
Date: 2026-11-08.

## Context

Ties were only made by `LayoutPlan`, between the pieces of a note that it splits.
`T` enters a chord tied to the one before, and slurs turn into ties on the same pitch.
So the document needs ties.
In a chord, each note can be tied or not.
MNX writes a tie on the note it starts from, with the ID of the note it ends on.

## Decision

- `Note::tied` means the note is tied to the note of the same pitch in the next note event of its voice.
- The note that ends a tie is not stored.
  It is found when the layout runs.
- A rest, or a next note event without the pitch, leaves the tie without an end, and nothing is drawn.
- A note tied from the note event before gets no accidental, as a piece of a split note does.

## Alternatives

- Store the ID of the note that ends the tie, as MNX does.
  The ID must be fixed when the events between change: an insert before the end, or a change of pitch.
  The flag stays right as long as the next note keeps the pitch.
- Store ties in the voice, as pairs of notes.
  It keeps notes simple, but every change of the notes must keep the pairs in step.

## Consequences

- Inserting an event between two tied notes ends the tie, because the new next event has another pitch or none.
  That is what a tie means, so it is not fixed up.
- Reading and writing MNX ties map the target ID to the flag and back.
- A tie to a note in another voice cannot be stored.
