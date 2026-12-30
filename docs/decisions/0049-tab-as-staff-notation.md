# 0049. Draw tablature as a notation of a staff

Status: accepted.
Superseded in part by 0067: `Alt` + `Up` and `Down` move between the rows, and `Tab` is the tie.
Corrected on 2026-12-30: Japanese band scores show a bass with a standard staff and a tab staff too, not often as a tab staff alone. The decision stays.
Date: 2026-12-03.

## Context

A band score shows a guitar as a standard staff with a tab staff under it, and a bass often as a tab staff alone.
The two staves of a guitar show the same notes.
The model has `Part`, `Staff` and four voices per staff (`0026`).

## Decision

- A `Staff` has a notation: `standard`, `tab` or `both`.
  `both` draws a standard staff and a tab staff under it, from the same voices.
- The rows of a staff are the staves that it draws.
  The cursor gets a row.
  `Tab` moves it between the two rows of a `both` staff.
  `Alt` + `Up` and `Down` still move it between staves, and keep the kind of row where they can.
- The notation is saved as vendor data on the MNX part, one for each staff: `"_x": {"keyscore": {"staffNotations": ["both"]}}`.
  It is left out when every staff of the part is `standard`.
  MNX has no way to say it.
  Its staff configs give only the number of lines, and its layouts can show a staff twice, but cannot say which is tablature.
- The tab staff draws the rhythm in `both` too, as Japanese band scores do, and a setting will turn it off.

## Alternatives

- A tab staff as a second `Staff` of the part, with its own voices that copy the notes of the first.
  The two would have to be kept equal on every change, and undo would change two staves.
- A tab staff as a second `Staff` that points to the voices of the first.
  It is the same as a notation, but every reader of `Staff` would need to know which staves own voices.
- A notation for the whole part.
  A piano part with a guitar staff is rare, but a staff is where the drawing differs.

- `Alt` + `Up` and `Down` by rows, so the standard row and the tab row of a staff are two steps.
  Going from the tab row of one guitar to the tab row of another would take two keys, and the meaning of `Alt` + `Up` would depend on the notation.

## Consequences

- One set of notes, so the staves cannot disagree.
- `LayoutInflater` makes two staff layouts for one staff in `both`, and the cursor and hit testing must know the row.
- The cursor still addresses a voice by part, staff and voice, and the row only decides how input is read.
- Other programs open a file with tab positions and draw it as they choose, because they ignore the vendor data.
