# 0016. Show the clef and key at the start of each line in a system header

Status: accepted.
Date: 2026-11-08.

## Context

Each line of a score starts with the clef and the key signature in effect.
They are not events at that time, so no measure has them.
They depend on where the line breaks, and roadmap step 6 needs a measure layout that does not.

A clef change at a barline makes this harder.
If the measure after the barline drew the new clef, a line that starts with that measure would show the clef twice: in the header and in the measure.

## Decision

- A `SystemHeaderLayout` starts each system.
  It shows, for each staff, the clef and the key signature in effect at the start of the system.
  It holds staves and columns like a measure, so `LayoutDimensioner` and `LayoutAligner` work on both through `ColumnsLayout`.
- A clef change at a barline is written before the barline, at the end of the measure before.
  This is how engravers write it.
  The new clef is then part of the measure before, and the header of the next line shows it again, as a courtesy clef at the end of a line does.
- The clef at the start of the piece is only in the header.
- A header element has the ID of the event in effect, or `ID::zero()` when there is none.
  A click on a header clef selects the clef event that it shows, and every place that shows the same clef event is selected with it.
- A key change inside the piece is not drawn in the measures yet.
  Engravers write it after the barline, so it cannot move to the measure before as a clef change does.
  A measure that starts a line would then need a second width, without its key signature column.
  This is left for roadmap step 6, which decides what a cached measure layout depends on.

## Alternatives

- Keep a clef change at the start of its measure, and hide it when the measure starts a line.
  The measure would have two widths, and the line breaker would have to know both.
- Make the header part of the first measure of each line.
  The first measure would then depend on the line break.
- Give header elements no ID.
  The clef at the start of the piece could not be selected any more.

## Consequences

- A measure layout does not change when the line breaks change.
- The line breaker needs the width of the header for each measure that can start a line.
- A clef change is drawn at full size for now.
- A key change inside a line is not shown until roadmap step 6.
