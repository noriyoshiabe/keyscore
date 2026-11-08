# 0025. Store slurs in the voice, from one event ID to another

Status: accepted.
Date: 2026-11-08.

## Context

`S` turns slur on, and while it is on, each new chord joins one slur with the chords before.
A slur spans events, often over barlines and line breaks.
Events move when notes are inserted or deleted before them.
MNX writes a slur on the event where it starts, with the ID of the event where it ends.

## Decision

- A `Voice` holds a list of `Slur`s.
  A slur has the IDs of its start and end events.
- `Document::addSlur`, `removeSlur` and `setSlurEnd` change them.
  Extending a slur to a new chord moves its end.
- The layout draws a slur from the first piece of the start event to the last piece of the end event.
  A slur whose start or end is not in the layout, such as an event that an undo removed, is not drawn.
- Slurs stay in one voice.

## Alternatives

- Store the start and end times.
  Every shift of events would have to move them, and an insert at the same time would be ambiguous.
- A flag on each event, slurred to the next, like ties (see `0024`).
  Two slurs that meet on one event, the end of one and the start of the next, could not be told from one long slur.
- Store slurs on the start event, as MNX does.
  Finding all slurs to draw would walk every event, and the event types would grow.

## Consequences

- Inserting and deleting events before or inside a slur needs no change to it.
- Deleting the start or end event leaves a slur that is not drawn.
  The delete command must remove or shorten the slur, so that undo can bring it back.
- Slurs between voices or staves cannot be stored yet.
