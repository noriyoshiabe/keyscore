# 0009. Modeless keyboard input with typed note values and chords by held keys

Status: accepted.
The keys of `Up` and `Down` with modifiers are superseded by 0028.
The accidentals by modifiers and the keys of hold, slur and voice are superseded by 0059.
The note names on the letters are superseded by 0066.
Date: 2026-11-03.

## Context

Keyboard input is the main way to write a score in Keyscore.
Until now, `1`, `2`, `4` and `8` chose a note value and `C` to `B` inserted a note.
Shorter values, dots, tuplets, rests, chords, ties and slurs had no keys.
The full key list is in `docs/input.md`.
This record keeps the reasons for its main choices.

## Decision

- There is no separate input mode.
  The cursor is always where the next note goes, and notes are inserted (see `0001`).
- A note value is chosen first, and stays in effect for the notes after it.
- A note value is typed as a sequence: the denominator, then dots, then `/` and a tuplet number.
  For example `1` `6` is a 16th note, and `8` `/` `3` is an eighth triplet.
  A note name key, `Space` or `Enter` confirms it.
  An invalid value stays on screen with an error, so it can be fixed with `Backspace`.
- A note is inserted when its key goes down.
  More note keys pressed while one is down add to the same chord.
  When all note keys are up, the chord is finished and the cursor moves on.
- Hold (`H`) keeps a chord open after the keys go up, until `Enter`.
- `Space` inserts a rest.
- `T` repeats the chord before the cursor, tied.
  `S` turns slur on and off, and a slurred note with the same pitches becomes a tie.
- `Ctrl` with an arrow moves by a larger unit.
  `Left` and `Right` move by event, and `Ctrl` + `Left` and `Right` by measure.
  `Ctrl` + `Up` and `Down` move between staves.
  `V` moves between voices.
- Range selection, when it comes, adds `Shift` to the moves: `Shift` + `Left` and `Right`, and `Shift` + `Ctrl` with any arrow.
  `Shift` + `Up` and `Down` alone move the octave instead (see `0010`).
- `Alt` + `Up` and `Down` have no meaning for now.

## Alternatives

- One key per note value, as in many editors: `1` to `9` for 64th to whole notes.
  It is fast, but the keys do not say the value, and tuplets need other keys.
  Typing the denominator reads like the value itself and grows to any tuplet.
- An input mode that is turned on and off, as in Dorico.
  Keyscore is keyboard-first, so the cursor is almost always in use.
  A mode would add a step and a state to keep in mind.
- Chords with a modifier or a separate key, for example `Alt` + note name to add to the chord.
  It is safe against fast typing, but slower for chords.
  Fast typing often presses the next key before the last one is up, which would make a chord by mistake.
  This is the main risk of the chosen way.
  A prototype checks it early, and if it fails, chords move to hold or a modifier.
- `Alt` + `Up` and `Down` to move between staves.
  It works, but the larger moves would use two modifiers, `Ctrl` across time and `Alt` across staves.
- `Shift` + `Up` and `Down` to extend a range selection across staves, as in many editors.
  In Keyscore, `Up` and `Down` change the pitch and do not move the cursor, so `Shift` with them has no "extend" meaning to keep.
- Accidentals typed after the note name, as in LilyPond.
  Modifiers keep one key press per note.

## Consequences

- One key press enters a note in the common case.
- The input state grows: the typed note value, the held keys, hold, slur and the octave.
  The status area must show it.
- Key-up events matter now.
  Key repeat must be ignored, and losing focus must release the held keys.
- Some keyboards cannot report many keys down at once.
  Large chords may need hold on them.
- `Shift` + `Up` and `Down` are the one exception to "`Shift` extends the selection".
- On macOS, `Ctrl` is the Command key (see `0012`).
  Command with `Up` and `Down` usually goes to the top or bottom of a document in other apps.
- `Alt` + `Up` and `Down` are free, for example to choose one note inside a chord later.
