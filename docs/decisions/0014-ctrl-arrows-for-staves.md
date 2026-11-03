# 0014. Move between staves with `Ctrl` + `Up` and `Down`

Status: accepted.
Date: 2026-11-03.

## Context

`0009` moves between staves with `Alt` + `Up` and `Down`, while `Ctrl` + `Left` and `Right` move by measure.
The two kinds of larger move used different modifiers.
`0013` moved the octave to `Shift` + `Up` and `Down`, so `Ctrl` + `Up` and `Down` became free.

## Decision

- `Ctrl` with an arrow moves by a larger unit.
  `Ctrl` + `Left` and `Right` move by measure, and `Ctrl` + `Up` and `Down` move between staves.
- Range selection, when it comes, adds `Shift` to these keys.
  `Shift` + `Ctrl` + `Up` and `Down` extend it across staves.
- `Alt` + `Up` and `Down` have no meaning for now.

## Alternatives

- Keep `Alt` + `Up` and `Down`.
  It works, but there are two modifiers for one idea.
- `Alt` + `Up` and `Down` to choose a note inside a chord, and staves on `Ctrl`.
  It may be useful later, since `Up` and `Down` act on the whole chord, but it is not decided yet.

## Consequences

- The keys for moving the cursor follow one rule.
- `Shift` + `Up` and `Down` still move the octave and do not extend a selection.
  This is the one exception, and it is accepted because `Up` and `Down` change pitch rather than move the cursor.
- On macOS, `Ctrl` is the Command key (see `0012`).
  Command with `Up` and `Down` usually goes to the top or bottom of a document in other apps.
