# 0036. Do not store rests

Status: accepted.
Date: 2026-12-01.

## Context

`Space` inserted a note event without notes, which the layout drew as a rest.
Gaps were drawn as rests too, by `RhythmSpelling` (`0014`, `0035`).
So the same silence could be stored as rest events or left as a gap, and the two were written differently.
Two quarter rests that were typed stayed two quarter rests where the rules would write a half rest.
A saved file wrote every gap as rests, so reading it back turned the gaps into rest events (`0032`).
In Dorico, rests are implicit: they fill the time between notes and follow the meter, unless their duration is forced.
Keyscore has no forced durations (`0033`).

## Decision

- Rests are not stored.
  The time between note events stays empty, and the layout draws rests in it by the rules of the meter.
- `Space` inserts empty time of the note value at the cursor, and moves the later events of the voice back.
  In a tuplet it leaves the part empty, and with a tuplet value outside a group it starts a group.
  Past the end of the piece it adds the measures that it reaches (`0034`).
- `Backspace` and `Delete` in a gap take out the rest that the layout draws next to the cursor, and move the later events forward.
  After the last event there is nothing to move, so `Backspace` only moves the cursor.
  In a group they only move the cursor, unless the group has no notes, which is deleted.
- The cursor stops at each drawn rest, as at an event.
- `DocumentParser` reads the rests of MNX as empty time.
- A chord before a rest is not the chord before the cursor, for ties and slurs.
- This supersedes the part of `0027` that enters and deletes a rest as a chord.

## Alternatives

- Keep rest events, and join the rests that the rules would write as one.
  Every edit near a rest would have to merge and split rest events, and gaps and rests would still be two ways to say the same thing.
- Keep rest events only where they were typed, as explicit rests.
  Without forced durations, they would only differ from gaps in being harder to keep tidy.

## Consequences

- A rest cannot be selected, because it has no ID.
  What a selected rest could do is left to the design of range selection.
- A voice with only rests in a measure draws nothing there, except the first voice, which is filled in every measure.
- Saving and reading back keep the document as it was, as far as rests go.
