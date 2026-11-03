# 0014. Split events into measures in `LayoutPlan`

Status: accepted.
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

## Alternatives

- Let the layouts hold their `NotePlan`.
  The plan only lives during inflation, so it would need shared ownership for this one use, and layouts would depend on it.
- Make a copy of the `NoteEvent` for each piece, with the same ID.
  The layouts would stay as they are, but the notes would also need copies, because each `Note` points to its parent event.
  A copy of a model object that is not in the model is also easy to mistake for the real one.

## Consequences

- The model stays free of notation details.
- Each new value that a layout needs from the plan has to be copied in `LayoutInflater`.
