# 0060. Enter time signatures, key signatures, clefs and barlines in a field of the status area

Status: accepted.
Date: 2026-12-11.

## Context

Roadmap step 15b adds the commands to insert and change time signatures, key signatures, clefs and barlines at the cursor.
Each of them has many values, such as 3/4, 6/8 or E flat major, so one key for each value would take too many keys.
`0059` keeps `Shift` + `M`, `K`, `C` and `B` for them, as Dorico has them.

A voice stores its events by time (`0001`), and so do the time signatures, key signatures, barlines and clefs.
`TimeTable` counts the measures on the assumption that every time signature starts a measure.

## Decision

- `Shift` + `M`, `K`, `C` and `B` open a field for the time signature, the key signature, the clef and the barline, as the popovers of Dorico do.
  The field is in the status area.
  The keys typed in it show there, `Enter` confirms it, `Esc` cancels it, and `Backspace` takes back the last key.
  While it is open, the keys are its text, and no other command works.
  A value that is not valid stays with an error, as a note value does.
- An open chord is finished before the field opens.
- What is typed:
  - A time signature is the count, `/` and the unit, such as `3` `/` `4`.
  - A key signature is the name of a major key, with the accidental keys of `docs/input.md` before it, such as `-` `E` for E flat major.
  - A clef is `G`, `F`, `C` or `P`, with the number of its line from the bottom after it if needed, such as `C` `4` for the tenor clef.
  - A barline is `R` for a regular one, `D` for a double one and `F` for a final one.
- Where it goes:
  - A time signature and a key signature go to the start of the measure of the cursor, for all parts.
  - A clef goes to the time of the cursor, on the staff of the cursor, from any of its rows.
  - A barline is the first one at the cursor or after it.
- A value typed again at the same place takes the place of the one there.
  A value that is already in effect before the place removes the one there.
  So a regular barline removes the barline there, and the time signature, key signature and clef at the start of the piece can only be replaced.
- The notes and the clefs keep their times.
  A new time signature moves the barlines after it, and the notes are written in the new measures.
- The time signatures, key signatures and barlines after a new time signature keep their measure numbers.
  They move to the times of those measures in the new time.
- A confirmed field is one undo step.

## Alternatives

- Keys for each value, such as a key for 4/4 or for the treble clef.
  There are too many values, and they would take keys that later commands need.
- A dialog of the app.
  It needs QML and a mouse, and keys typed by `--keys` cannot reach it.
- Keep the later time signatures, key signatures and barlines at their times, as Dorico does.
  A time signature that no longer starts a measure in the new time would then need a shorter measure before it.
  `TimeTable` cannot count such a measure yet.
  It is the same work as pickup measures, so it is decided again with them.
- Refuse a new time signature where time signatures, key signatures or barlines come after it.
  Nothing would move out of place, but a time signature could only be entered at the end.

## Consequences

- Entering the music from the start, a time signature or a key signature at the cursor changes nothing after it.
- A time signature changed before later ones moves the barlines under the notes after it.
  The notes and a key signature after it can then fall in different measures than before.
  Rests entered or deleted in each voice bring them together again.
- Moving a time signature, a key signature and a barline together needs one command that keeps the old ones for undo.
- The status area shows the field, so it can grow into a field for other things with text, such as tempo.
