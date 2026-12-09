# 0053. Draw a tab staff as a row of its staff, with SMuFL glyphs

Status: accepted.
Date: 2026-12-09.

## Context

A staff draws a five-line staff, a tab staff, or both (`0049`).
The layout had one `StaffLayout` for each staff, at a fixed distance from the next, and every element of a staff read the five-line staff.
The ties, slurs and tuplet brackets are found by walking the note events and rests of each staff.
A tab staff needs digits for its frets and a clef.
SMuFL has tab clefs for four and six lines, but no digits meant for frets: scores take them from a text font.
Keyscore has no text font yet.

## Decision

- A staff gets one `StaffLayout` for each row.
  The row knows its kind and its number of strings, and gives its top line, bottom line and middle to its elements.
  Each row stands a fixed gap under the bottom line of the row above, so rows of other heights stack.
- The tab staff has its own element types, `TabNoteEventLayout` and `FretLayout`.
  The code that finds ties, slurs and tuplets looks for `NoteEventLayout` and `RestLayout`, so it does not see the tab staff.
- The lines are 1.5 staff spaces apart.
  This leaves room for a fret between two lines.
  The SMuFL tab clefs fit it: the clef for six lines is about 6 staff spaces high, in a staff of 7.5, and the clef for four lines about 4, in a staff of 4.5.
  A tab staff of five lines, 6 staff spaces high, takes the clef for six, and one of four or fewer lines the clef for four.
- The frets are the fingering digits of SMuFL, which are upright and about one staff space high.
  `LayoutContext::glyphsForFret` is the one place that chooses them.
  Whether frets move to a text font is decided when Keyscore has one.
- A tab staff stops its lines around each fret, instead of painting white behind the digits.
  White would show on a selection or on a ground that is not white, and would leave extra shapes in the SVG snapshots.
- The tab staff draws the time signature, in `both` too, so that it reads alone.
- The cursor stays on the first row of the staff until the cursor has a row in roadmap step 14c.

## Alternatives

- One `StaffLayout` for a staff in `both`, with both staves inside it.
  Every element would need to know which of the two it is on, and the five-line staff would no longer be at a fixed place in its layout.
- The same `NoteEventLayout` on the tab staff, in a tab mode.
  Ties, slurs and tuplets would be found twice, and every method of the class would branch on the mode.
- A text font for the frets now.
  It needs the choice of a font that also writes lyrics in Japanese and the text of techniques, and a way to lay out text.
  That is a decision of its own, and frets only need ten digits.
- Time signatures on the five-line staff only in `both`, as some scores do.
  A reader of the tab staff, who is the usual reader in a band, would lose the meter.

## Consequences

- A new kind of row, such as a rhythm staff of slashes, is one more `StaffRow` with its own elements.
- Elements of a staff that are not on the five-line staff, such as barlines and time signatures, read the lines of their row instead of fixed numbers.
- Collisions between the voices on a tab staff are left as they are, with those on the five-line staff.
- The gap between rows is fixed, as the distance between staves was, and does not make room for what reaches out of a row.
