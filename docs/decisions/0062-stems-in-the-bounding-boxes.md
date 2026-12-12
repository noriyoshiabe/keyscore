# 0062. Stems, flags, ties, slurs and tuplet brackets in the bounding boxes

Status: accepted.
Date: 2026-12-12.

## Context

The box of a note event on a five-line staff held only its noteheads and accidentals.
Its stem and its flag were drawn outside the box.
So the column of an up stem with a flag left no room for the flag, and it could run into the next note or the barline.
The system did not know how high its stems reached either.
The layout left a fixed room of 4 staff spaces above each system for them, which also held the ties, slurs and tuplet brackets that the connectors add.
The note events of a tab staff already had their stems and flags in their boxes.

## Decision

- The box of a `NoteEventLayout` holds its stem and its flag, as the box of a `TabNoteEventLayout` does.
  The width of a column then takes the flag, and the box of a staff, a measure and a system the stems.
- `NoteEventLayout::top` and `bottom` are the edges of the box, so slurs and tuplet brackets clear the flags too.
- The connectors run before the systems stand on pages, because they work in the coordinates of the systems.
  `SystemLayout::fitConnections` then grows the box of each system over its ties, slurs and tuplet brackets.
- The fixed room above each system goes.
  A system stands under the one before by the larger of two distances:
  2 staff spaces between their boxes, and 8 staff spaces from the bottom line of the one before to its top line.
  The second keeps systems with little above and below their staves from coming close.

## Alternatives

- Keep the fixed room above each system, and only widen the columns for the flags.
  A tall stem, a high slur or a tuplet bracket over high notes can still be cut off or touch the system above.
- Keep only the gap between the boxes.
  Systems whose boxes hold only the staff and the clef would come within a few staff spaces of each other.

## Consequences

- An up stem with a flag has room before the next column.
- Two notes with down stems and flags can still touch, because columns have no minimum gap between them.
  Beams will join most of such notes.
- The gaps between systems now follow what they hold, as the distances between staves later should.
- Every snapshot moves, because the first system of a page now starts at the top margin.
