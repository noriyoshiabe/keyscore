# 0014. Split events into measures in `LayoutPlan`

Status: accepted.
Partly superseded by 0015: the drawing of ties.
Date: 2026-11-03.

## Context

A `Voice` stores events by absolute time, and `0001` leaves the cutting into measures to `LayoutPlan`.
A note that crosses a barline is one event in the model and several written notes on the page.
The layouts need to know the time and the note value of what they draw, and these differ from the ones of the event.

## Decision

- `LayoutPlan` lists each written piece of a note event as a `NotePlan`.
  A `NotePlan` points to the event, for its ID and notes, and has its own time and note value.
- `LayoutInflater` copies these values to the layouts.
  A layout does not hold the plan.
- The layouts read the time and the note value only from what was copied, not from the event.
- `LayoutPlan` makes up the rests that fill gaps.
  They are not in the document and have no ID, so they cannot be selected.
  Whether generated elements should be selectable is left for the selection design.
- The first voice of a staff is filled in every measure.
  Other voices are filled only in the measures where they have events, so an empty second voice adds no rests.
- `NoteLayout` draws the tie to the next piece, from an end point that `LayoutTieConnector` sets after the alignment.
  A tie is not an element.
  It takes no column, no view and no click, like a stem or a ledger line.
- `LayoutTieConnector` adds up measure widths, because all measures stand in one row for now.
  Roadmap step 5 replaces this with a calculation after a line is placed.

## Alternatives

- Let the layouts hold their `NotePlan`.
  The plan only lives during inflation, so it would need shared ownership for this one use, and layouts would depend on it.
- Make a copy of the `NoteEvent` for each piece, with the same ID.
  The layouts would stay as they are, but the notes would also need copies, because each `Note` points to its parent event.
  A copy of a model object that is not in the model is also easy to mistake for the real one.
- Make a tie an `ElementLayout` with its own view.
  It would need an empty column in the aligner, and its wide bounding box would catch clicks meant for the notes under it.
  Ties can become elements when they can be selected.
- Store the rests that fill gaps in the `Voice`.
  Every insert and delete would then have to add, shorten and remove them.
- Fill every voice in every measure.
  Rests of a mostly empty second voice would crowd the first voice.
- Leave the drawing of ties to roadmap step 5.
  Until then, split notes would look like separate notes.

## Consequences

- The model stays free of notation details.
- A voice that keeps being edited never has to take care of rests that it did not ask for.
- A rest that fills a gap cannot be the target of a command by its ID.
- Each new value that a layout needs from the plan has to be copied in `LayoutInflater`.
