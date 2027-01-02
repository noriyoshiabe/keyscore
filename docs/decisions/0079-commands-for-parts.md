# 0079. Add, remove, move and change parts with fields and presets

Status: accepted.
Date: 2027-01-02.

## Context

A song has several parts, and a new document has one.
Until now only a file could have more.
`0060` has fields for values with many choices, which also fit the instruments.

## Decision

- `Shift` + `P` opens a field to add a part under the part of the cursor, and `Shift` + `O` one above it.
  `O` opens a line above in Vim, and is next to `P`.
- The instruments are presets: `G` a guitar, `GD` one in drop D, `B` a bass, `B5` one with five strings, `V` vocals and `K` a keyboard.
  A guitar and a bass get both staves, as Japanese band scores have them.
- `Alt` + `Shift` + `Backspace` or `Delete` removes the part of the cursor.
  The last part stays.
  The piece keeps its measures, so that removing a part does not cut the others short.
- `Alt` + `Shift` + `Up` and `Down` move the part of the cursor, as `Alt` with them moves the cursor.
  So `Alt` + `Shift` with a key acts on the part itself.
- `Shift` + `I` changes the instrument of the part: its name, its tuning, its staves and the clefs at the start.
  - The notes keep their written pitches.
  - A note stays on its string if the string plays it in the new tuning, with the fret that it then has.
    Otherwise it gets a string by `0051`.
    This is what `0048` left open.
  - A part that had a tuning and gets another keeps its notation.
  - A staff that the instrument does not have is removed.
    If it has notes, the change is refused.
- `Shift` + `N` changes the notation of the staff of the cursor: `S` a five-line staff, `T` a tab staff or `B` both.
  A part without a tuning has no strings for a tab staff, so `T` and `B` are refused there.
- Undo brings back the same objects, because later commands on the undo stack hold them.

## Alternatives

- Keep the frets when the tuning changes, and change the pitches.
  It fits a song that is played with the same fingers on a guitar tuned down.
  But a wrong choice of tuning is found after notes are entered, and then the notes should stay.
- `-` in the fields that add a part, to remove one.
  It saves a key, but a field that says to add a part is no place to look for it.
- Ask before a part is removed.
  Three keys together are hard to press by mistake, and undo brings the part back.
- Only one field that always adds under the cursor, and a move after it.
  Vocals over a guitar would take two steps.
- Give a part without a tuning the guitar when it gets a tab staff, as a key in debug builds did.
  A wrong guess, such as for a bass, would be hard to see.
- Names typed by the user.
  Japanese names need a field that takes text from an input method, which comes with the lyrics in roadmap step 30.

## Consequences

- While a chord is open, `Shift` with `O` or `P` is a note, as for `S`, `H` and `K`.
- The preset is not saved, only what it gives the part.
- The command search of roadmap step 22 can call the methods of `Editor` behind the fields, with the instrument given.
