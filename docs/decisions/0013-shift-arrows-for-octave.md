# 0013. Move the octave with `Shift` + `Up` and `Down`

Status: accepted.
The keys for range selection across staves are superseded by 0014.
Date: 2026-11-03.

## Context

`0010` moves the octave with `Ctrl` + `Up` and `Down`.
The note names `A` to `G` are all under the left hand, so chords are held with the left hand.
The right hand then has to press `Ctrl` and an arrow together.
The right `Ctrl` is far from the arrows, and some laptops have none.

## Decision

- `Shift` + `Up` and `Down` move the octave, with the same behavior as in `0010`.
- `Ctrl` + `Up` and `Down` have no meaning in input.
- Range selection, when it comes, uses `Shift` + `Left` and `Right` across time, and `Shift` + `Alt` + `Up` and `Down` across staves.
  This mirrors `Alt` + `Up` and `Down`, which move the cursor between staves.

## Alternatives

- Keep `Ctrl` + `Up` and `Down`.
  It is hard to press with the right hand alone while the left holds a chord.
- `Shift` + `Up` and `Down` to extend a range selection across staves, as in many editors.
  In Keyscore, `Up` and `Down` change the pitch and do not move the cursor, so `Shift` with them has no "extend" meaning to keep.

## Consequences

- The right `Shift` sits next to the arrow keys on most keyboards, so the octave is one hand's move.
- `Shift` also makes a sharp with a note name.
  A note name pressed while `Shift` is still down gets a sharp.
- Range selection across staves needs three keys.
