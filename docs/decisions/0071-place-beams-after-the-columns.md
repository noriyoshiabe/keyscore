# 0071. Place beams after the columns

Status: accepted.
Date: 2026-12-30.

## Context

The height of a beam depends on all of its notes, and its slant on how far apart they stand.
The columns of a measure move when its line is justified, after the elements were measured.
But the width of a column depends on whether a note has a flag.
Since beams never cross a barline (`0070`), a beam belongs to one measure layout, and needs nothing from the system.

## Decision

- `LayoutInflater` joins the note events into `Beam`s, which their `StaffLayout` keeps and draws.
  A note event in a beam has no flag, so its column is measured without one.
- `ColumnsLayout::placeColumns` places the beams each time it has moved the columns.
  Then the stems are made to end at the beams, and the boxes grow with them.
- All stems of a beam go the same way, by the rule of `0030` for the notes of all of them.
- The slant is half of the interval between the first and the last note, up to one staff space, and up to 1/4 of the width of the beam.
  It is flat when an inner note is closer to the beam than both outer notes.
- The stems of the outer notes have the usual length on average.
  Each stem has a shortest length, which leaves room between the notehead and the innermost beam, and reaches at least the middle of the staff.
- The thickness and the spacing come from the engraving defaults of the font.

## Alternatives

- A beam as an `ElementLayout` with a view.
  An element has a column, a margin and a model ID, and a beam has none of them.
- Draw the beams from the system, as ties and slurs.
  That is for elements across measures (`0015`), and it would take the stems out of the boxes of their measures.
- Fix the height of both ends when the elements are measured.
  The inner stems still depend on where the columns stand, and could become too short.

## Consequences

- Slurs and tuplet brackets clear the beams, because they use the boxes of the note events.
- The ends of a beam can leave a thin gap to a staff line.
  Moving them to sit on, hang from or straddle the lines is in roadmap step 52.
- A beam has no ID, so it cannot be selected.
