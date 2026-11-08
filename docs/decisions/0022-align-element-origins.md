# 0022. Align the origins of elements in a column, with a leading width for what stands left

Status: accepted.
Date: 2026-11-08.

## Context

Notes need accidentals before them.
A column (`Alignment`) put the left edges of its elements at one x.
An accidental widens a note to the left, so with left edges aligned, a note with an accidental would no longer line up with the notes at the same time on the other staves.
Inside a chord, the notes with and without accidentals would not line up either.

## Decision

- An `ElementLayout` gives `leftBearing`: the width of what stands left of its origin.
  It is 0 for every element but notes and note events.
- A column keeps `leading`, the largest `leftBearing` of its elements.
  Its width is the leading plus the widest part right of the origins.
- `LayoutAligner` puts the origin of each element at the leading of its column.
  So all noteheads at one time line up, and accidentals stand in the leading.
- The accidental is part of `NoteLayout`.
  `NoteEventLayout` places the accidentals of a chord in columns, so that they do not touch.

## Alternatives

- A column of its own for accidentals, before the note events at the same time.
  It needs no change to alignment, but the left margin of a note at the start of a measure would fall between the accidental and the note.
  It would need a special rule for that.
  An accidental narrower than the column would also stand apart from its note.
- Keep left edges aligned, and shift notes without accidentals.
  It is the same as a leading width, but spread over the elements instead of the column.

## Consequences

- Noteheads line up across staves and inside chords, with or without accidentals.
- Other things that stand left of a note can use the same width.
  Examples are a notehead on the other side of the stem in a chord with a second, and grace notes.
- `baseline` of a note counts from the bottom of its box, which an accidental can lower.
  `NoteLayout::baseline` gives the staff position of the note from there.
