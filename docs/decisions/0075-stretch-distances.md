# 0075. Stretch the distances between notes, not the free space

Status: accepted.
Date: 2026-12-30.

## Context

`0017` stretched only the free space after each note, and kept the width of the noteheads and the accidentals.
A 16th has almost no free space, so a stretched line widened its eighths and hardly its 16ths.
In a line with both, an eighth took about twice the distance of a 16th instead of the golden ratio of `0074`, and accidentals made even notes uneven.
Every line but the last is stretched, so most of a score was affected.

## Decision

- One factor k multiplies the distances of a line, from notehead to notehead.
- A column whose noteheads, accidentals and minimum gap need more than its distance takes what it needs.
  So the space after a column is `max(0, d * k - o)`, with its distance d and the part o that is filled.
- `SystemLayout::justify` finds k by taking all columns, and dropping those that have no free space at the k found, until none is dropped.
- The natural width, which `LineBreaker` reads, is the width at k = 1, as before.

## Alternatives

- Keep one division for k, as in `0017`.
  It needs a width that grows evenly with k, which only the free space gives.
  `0073` turned down the larger of two spaces for this reason, but the few steps to find k are cheap.

## Consequences

- A stretched line keeps the golden ratio, and accidentals that fit do not move the notes.
- 32nds and shorter notes, which the minimum gap sets, stretch only once their distance is larger than what they need.
- The width of a line is no longer linear in k, so code that needs the width at a factor asks `ColumnsLayout::widthAt`.
