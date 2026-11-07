# 0020. Draw a key change after the barline, and leave it to the header at a line start

Status: accepted.
Date: 2026-11-08.

## Context

`0016` drew the key signature only in the system headers.
A key change inside the piece was not drawn.

Engravers write a key change after the barline, at the start of its measure.
It cannot move to the measure before, as a clef change does.
When the measure with the key change starts a line, the system header already shows the new key, so the measure must not show it again.
So the measure has two forms, and the line breaker must know the width of both.

Engravers also write naturals that cancel the old key, and a courtesy key signature at the end of the line before a key change at a line start.

## Decision

- `LayoutPlan` gives a key change to the measure where it starts.
  The key at the start of the piece goes to no measure, as the first clef does.
- A measure with a key change gets two measure layouts: one with the key signature, and one without it for the start of a line.
  Their keys in the cache differ, so each is cached on its own.
  Every other measure has one layout for both places.
- `LineBreaker` takes for each measure its width, its width at the start of a line, and the width of the header.
  A measure is taken into a line by its width with the key signature.
  If it starts the next line instead, the line goes on with its width at the start of a line.
- The naturals cancel each accidental of the old key that the new key does not have.
  A change to C major, or between sharps and flats, cancels all of them.
  A change to fewer of the same kind cancels the ones that are dropped.
  The naturals stand before the new key signature, on the staff positions of the old key.
- A line that is followed by a line starting with a key change ends with a courtesy key signature after its last barline.
  It shows the naturals and the new key, as a key change inside a line does.
  It belongs to the system, not to a measure, because it depends on the line break.
  `LineBreaker` adds its width when a line ends before such a measure.

## Alternatives

- One measure layout that hides its key signature at the start of a line.
  The layout would change with the line break, which `0016` and `0019` avoid, and the hidden column would still need its own width.
- Draw the naturals in the system header too.
  Engravers write them before the line break, in the courtesy key signature, so the new line starts clean.
- Cancel nothing when the key changes between sharps and flats, as some modern editions do.
  Writing them all is the older and clearer practice, and the rule is simpler.

## Consequences

- A measure with a key change is measured twice, once for each form.
- A courtesy key signature can make a line end one measure earlier.
- This completes what `0016` left for roadmap step 6.
