# 0050. Type frets with the digits on a tab row, and start a note value with `Q` on every row

Status: accepted.
Superseded in part by 0056: `Esc` and `Backspace` take back a waiting digit.
Superseded in part by 0059: `Shift` + `H` turns hold on or off.
Date: 2026-12-03.

## Context

Many guitarists think in frets, not in note names, so tablature needs fret input as well as the pitch input of `docs/input.md`.
The digit keys already type note values as a sequence, such as `1` `6` for a 16th or `8` `/` `3` for a triplet (`0009`).
Frets go from 0 to 24, so they need the digits too.
The maintainer finds the digit note values easy, and found it confusing that a key would mean another thing on another row.
Since `T` makes the chord before longer (`0037`), the note value changes less often than notes are entered.

## Decision

- On a tab row, the digit keys type frets on the string of the cursor.
  `Up` and `Down` choose the string.
- `Q` starts a note value on every row.
  The digits, `.` and `/` after it are typed, confirmed and cancelled as in `docs/input.md`.
  `Q` is next to `1` and `2` on every layout, and can be read as the quantity of time.
- On a standard row the plain digits still type note values.
  They may get another use later, such as degrees of the scale, and then only `Q` remains.
- A fret is one or two digits, without a timeout.
  `0` and `3` to `9` are done at once.
  `1` waits for a digit to make 10 to 19, and `2` for `0` to `4` to make 20 to 24.
  Any other key makes the waiting fret 1 or 2, and is then done as usual.
  `Enter` only confirms it, or in hold also finishes the chord.
- A fret inserts a note and moves the cursor on, as a note name does.
  Chords use hold: `H`, frets on several strings, then `Enter`.

## Alternatives

- `Alt` with the digits for note values on every row.
  It is awkward to hold `Alt` (Option) on a Mac while typing two or three digits.
- `Tab` before a note value.
  `Tab` is kept for moving between the standard row and the tab row (`0049`).
- Note values on `F1` to `F9`, so that the digits are free on every row.
  On a Mac the function keys need `Fn` unless a system setting changes, and a tuplet such as `4` `/` `3` reads less well as `F3` `/` `3`.
- Frets on `F1` to `F12`.
  Frets 0 and 13 to 24 would need other keys, and the `Fn` problem stays.
- A note value mode that stays on until it is left.
  A mode that ends by itself when the note value is confirmed needs no key to leave it.
- A timeout for two-digit frets, as some tablature editors do.
  A slow typist gets a wrong fret, and a fast one waits.
- A fret that does not move the cursor, so that a chord is typed string by string and `Right` moves on.
  A melody would need two keys per note.

## Consequences

- On a tab row, a melody is one key per fret, plus `Up` and `Down` for the string.
- A change of note value on a tab row is one key more than on a standard row.
- Two frets 1 and 2 in a row on one string need a key between them, such as `Right`.
- `Q` is taken on every row.
- The status area has to show the row, because the digits mean different things on the two rows.
