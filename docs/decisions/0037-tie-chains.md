# 0037. Store notes tied in every note as one event

Status: accepted.
Date: 2026-12-01.

## Context

`T` entered a chord with the pitches of the chord before and set `Note::tied` on the notes before (`0024`).
A note that crosses a barline was already one event, split and tied by the layout (`0001`, `0014`).
So the same sound could be one event or several tied events, and they behaved differently under edits.
A saved file writes both as tied notes, so the first read back as several events (`0032`).
Dorico treats a chain of tied notes as one note with the length of all of them, and writes the ties from the meter.
Keyscore now writes every note by the rules of the meter (`0033`, `0035`).

## Decision

- Notes tied in every note are one event.
- `T` makes the chord before the cursor longer by the note value, and moves the later events back.
  In slur, a chord with the same pitches as the chord before does the same.
  The slur that ends on the chord before stays.
- An event cannot be partly in a tuplet, so across the edge of a tuplet `T` enters a new chord and ties it, as before.
- `Note::tied` stays for these ties, and for a tie on some notes of a chord, as MNX files can have.
  Keyscore has no key for such ties yet.
- `DocumentParser` joins the events that are tied in every note into one, when they follow each other without a gap, on the same side of the edge of a tuplet.
  A slur on a joined event moves to the event they become.

## Alternatives

- Keep tied events, and join them only when reading.
  `T` would still make documents that the reader changes, and an insert before a tied note would move only its first part.
- Join tied events in the layout only.
  The document would still have two ways to say one note, and deleting a part of it would leave the other.
- Let an event go over the edge of a tuplet.
  Its parts would have different note values in and out of the tuplet, and `TupletGroup` holds only whole events.

## Consequences

- An insert before a long note moves all of it, and the layout ties it again where it now falls.
- A chord typed as two tied quarter notes is drawn as a half note where the rules write it so.
- Deleting a tied note deletes all of it.
- Tied events are left only at the edge of a tuplet and on some notes of a chord, so saving and reading back keep the document as it was.
