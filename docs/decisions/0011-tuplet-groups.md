# 0011. Store tuplets as groups in the voice

Status: accepted.
Which notes fill a group is made precise by 0015.
Date: 2026-11-03.

## Context

A voice stores events by absolute time (see `0001`).
A tuplet note has a duration such as 1/12 of a whole note.
The layout must draw a bracket and a number over the right notes.
MNX stores a tuplet as a container of events, with an inner and an outer duration.

## Decision

- A `Voice` holds a list of tuplet groups next to its events.
  A group has a start time, an outer length and a ratio, such as 3:2.
- The events keep their real durations, for example 1/12.
- The first note of a tuplet value at a place with no group creates a group.
  Later events move back by the outer length of the group at once.
  The next notes fill the group and do not move later events.
- A part of a group with no notes is drawn as rests.
- `shiftEvents` moves the groups with the events.
  Deleting all notes of a group deletes the group.

## Alternatives

- Find tuplets from the durations in the layout.
  It needs no new data, but it is ambiguous.
  For example, 1/12 + 1/6 + 1/12 can be one triplet group or two, and nested tuplets cannot be told apart.
- Store events inside tuplet containers, as MNX does.
  It breaks the flat list of events by time, which insert and shift rely on.

## Consequences

- Reading and writing MNX map the containers to and from groups.
- Insert inside a group needs its own rule: it fills a slot instead of moving later events.
- Nested tuplets need groups that contain groups.
  They are not planned yet.
