# 0058. Undo in an open chord takes back its last step

Status: accepted.
Date: 2026-12-10.

## Context

`0029` made undo in an open chord take out the note added last, with its moves by `Up` and `Down`.
Roadmap step 14c added two changes to an open chord that are not a note added at the end.

- A fret on a string that has a note in the chord takes the place of that note (`docs/tab.md`).
- `Shift` + `Up` and `Down` on a tab row move any note of the chord to another string.

Undo after either of them took out the note added last and nothing else.
A note that a fret replaced was lost, and a move to another string stayed.

## Decision

- While a chord is open, undo takes back its last step.
  A step is a note added, or a note moved to another string.
- Undo of a note added takes it out with its moves by `Up` and `Down`, as `0029` says.
  The note that it took the place of comes back, on its string, in its place among the notes.
- Undo of a move to another string takes the note back to its string, and the cursor with it.
  Each move is a step, also when moves of the same note after a finished chord join one undo step.
- Undo on the only note of the chord, which took the place of none, takes the chord out, as `0029` says.

## Alternatives

- Keep `0029` as it was.
  A wrong fret in hold would take out the note it replaced, which then has to be entered again.
- Join moves of the same note to another string into one step, as after a finished chord.
  In an open chord each key is checked as it is pressed, so taking back one move at a time loses nothing, and a move can be done again with one key.
- Make moves by `Up` and `Down` steps too.
  `0029` keeps them with their note, because they are part of entering it.

## Consequences

- Undo in an open chord follows the keys back one at a time, except moves by `Up` and `Down`.
- The open chord keeps a list of its steps.
