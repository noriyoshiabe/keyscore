# 0067. Put the tie on `Tab`, and move between rows with `Alt` + `Up` and `Down`

Status: accepted.
Date: 2026-12-18.

## Context

The piano keyboard of `0066` makes `T` the key of F sharp.
`T` was the tie (`0059`), and ties are entered as often as note values, so the tie needs one key without a modifier.
The free letters, such as `R`, `Z` and `C`, mean nothing for a tie, and `R` reads as a rest.

`Tab` moves the cursor between the standard row and the tab row of a `both` staff (`0049`).
`Alt` + `Up` and `Down` move it between staves, and keep the kind of row where they can.

## Decision

- `Tab` makes the chord before the cursor longer by the note value, as `T` did.
- `Alt` + `Up` and `Down` move the cursor by rows instead of staves.
  In `both`, the tab row is below the standard row.
  So `Alt` + `Down` goes from the standard row to the tab row of the same staff, and from there to the first row of the staff below.
- `Shift` + `T` stays free, such as for a tempo field as in Dorico.

## Alternatives

- `R` for the tie.
  It is next to the note keys, but reads as a rest, and `Space` is the rest.
- `Space` for the tie, and another key for the rest.
  Both mean something else in other editors.
- `Shift` + `T`.
  A tie with a modifier is slow, and `Shift` with a letter is for commands that open or switch something.
- Keep `Tab` for the rows, and move it to `Alt` + `Tab` or similar.
  `Alt` + `Tab` belongs to the system on Windows.

## Consequences

- The keys of the tie and of the rows are the ones that "Later" in `docs/roadmap.md` suggested.
- A move from a five-line staff to the staff below in `both` comes to its standard row, and then its tab row, one row at a time.
  The rule that keeps the kind of row across staves goes away.
- `Tab` is taken from the focus chain of Qt on the score, as it is now.
