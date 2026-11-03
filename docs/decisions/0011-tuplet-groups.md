# 0011. Store tuplets as groups in the voice

Status: accepted.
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
- The first note of a tuplet value at a place with no group of the same ratio creates a group.
  Later events move back by the outer length of the group at once.
- The next notes with the same ratio fill the group, whatever their base value, and do not move later events.
  Two 16th triplets in an eighth triplet group stay in that group, under one bracket.
- Only a different ratio inside a group, such as a triplet inside a triplet, needs a nested group.
- A part of a group with no notes is drawn as rests.
- `shiftEvents` moves the groups with the events.
  Deleting all notes of a group deletes the group.
- A group can start at any time.
  A group that crosses a barline stays one group, and the layout draws its bracket across the barline.

## Alternatives

- Find tuplets from the durations in the layout.
  It needs no new data, but it is ambiguous.
  For example, 1/12 + 1/6 + 1/12 can be one triplet group or two, and nested tuplets cannot be told apart.
- Fill a group only with the same tuplet value.
  Mixed values under one bracket are common, and this would need nested groups for them.
- Split a group at a barline, or refuse the insert that moves it there.
  A group cannot be split into valid parts, and refusing would break insert.
  A bracket across the barline is readable, and fits the fallback rule of `0003`.
- Store events inside tuplet containers, as MNX does.
  It breaks the flat list of events by time, which insert and shift rely on.

## Consequences

- Reading and writing MNX map the containers to and from groups.
- Insert inside a group needs its own rule: it fills a slot instead of moving later events.
- Nested tuplets need groups that contain groups.
  They are not planned yet.
- The layout must draw a bracket that spans two measures, and later two lines.
- Ordinary notes that end up off the beat are split with ties by the layout (roadmap step 4).
  Groups are never split.
