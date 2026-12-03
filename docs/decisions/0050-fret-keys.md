# 0050. Type frets with the digits on a tab row, and note values with `Alt` and the digits everywhere

Status: proposed. Under discussion in the project, not agreed yet.
Date: 2026-12-03.

## Context

Many guitarists think in frets, not in note names, so tablature needs fret input as well as the pitch input of `docs/input.md`.
The digit keys already type note values as a sequence, such as `1` `6` for a 16th or `8` `/` `3` for a triplet (`0009`).
Frets go from 0 to 24, so they need the digits too.
The maintainer finds the digit note values easy, and found it confusing that a key would mean another thing on another row.

## Decision

- On a tab row, the digit keys type frets on the string of the cursor.
  `Up` and `Down` choose the string.
- `Alt` with the digits types a note value on every row.
  On a standard row the plain digits still do it.
  The `.` and `/` of a note value need no `Alt`.
- A fret is one or two digits, without a timeout.
  `0` and `3` to `9` are done at once.
  `1` waits for a digit to make 10 to 19, and `2` for `0` to `4` to make 20 to 24.
  Any other key makes the waiting fret 1 or 2, and is then done as usual.
- A fret inserts a note and moves the cursor on, as a note name does.
  Chords use hold: `H`, frets on several strings, then `Enter`.

## Alternatives

- Note values on `F1` to `F9`, so that the digits are free on every row.
  On a Mac the function keys need `Fn` unless a system setting changes, and a tuplet such as `4` `/` `3` reads less well as `F3` `/` `3`.
- Frets on `F1` to `F12`.
  Frets 0 and 13 to 24 would need other keys, and the `Fn` problem stays.
- `Alt` with the digits for note values on a tab row only.
  It is the same keys, but `Alt` + digits would then mean nothing on a standard row, and the user has to know which row they are on.
- A timeout for two-digit frets, as some tablature editors do.
  A slow typist gets a wrong fret, and a fast one waits.
- A fret that does not move the cursor, so that a chord is typed string by string and `Right` moves on.
  A melody would need two keys per note.

## Consequences

- On a tab row, a melody is one key per fret, plus `Up` and `Down` for the string.
- Two frets 1 and 2 in a row on one string need a key between them, such as `Right`.
- `Alt` + digits is taken on every row.
- The status area has to show the row, because the digits mean different things on the two rows.
