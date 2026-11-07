# 0015. Draw elements across measures from the system

Status: accepted.
Date: 2026-11-08.

## Context

Roadmap step 6 caches measure layouts.
A cached measure can only be reused if its layout depends on nothing outside the measure.
A tie can join notes in two measures, and later slurs and beams will do the same.
`NoteLayout` drew the tie to the next piece, from an end point that came from the x of a note in another measure.
So the layout of a measure changed when a measure after it changed.

## Decision

- An element that crosses measures is not part of a measure layout.
  The measure layouts are placed in a `SystemLayout` first.
  Then `LayoutTieConnector` finds the ends of each tie in the coordinates of the system, and the system keeps the ties and draws them.
- Slurs and beams that cross a barline will follow the same path.
- The note still decides where a tie touches it: `NoteLayout::tieStart` and `tieEnd`.
- Container layouts get a `position` in their parent, and the views copy it.
  The views no longer decide where a measure or a staff goes.

## Alternatives

- Keep the tie on the note and recompute its end after the placement.
  The measure layout would still be changed from outside, so a cached measure would carry the tie of the last line it was in.
- Make a tie an element with its own view.
  `0014` gives the reasons against this, and they still hold.

## Consequences

- A measure layout depends only on its own content and the context at its start.
- A tie can be split at a line break by the system that knows where the line ends.
- The ties of a system are drawn before the measures, so they are under the notes.
- This supersedes the part of `0014` where `NoteLayout` draws the tie.
