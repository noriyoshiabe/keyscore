# 0001. Store voices by absolute time

Status: accepted.
Date: 2026-10-27.

## Context

The default input mode is insert.
Entering a note pushes all later notes in the voice back.
Notes can cross barlines, and time signatures can change.

## Decision

- A `Voice` stores its events by absolute time from the start of the piece, as Dorico does.
- A measure is the unit of layout, not the unit of storage.
- `LayoutPlan` cuts voices into measures.
  It splits notes that cross a barline, adds ties, and fills gaps with rests.
  The split pieces keep the ID of the original event.
- The cache key for a measure layout is a hash of the measure content (times relative to the measure start) and its context, not the measure number.
- A `ChangeSet` is a range of time.

## Alternatives

Store events per measure, as MNX does.

- An insert would push the last note of every later measure into the next measure, one by one.
- A note across a barline would be stored as two tied notes, and every edit would need to merge and split them again.
- A time signature change would rebuild every later measure.
- MNX import and export would be direct, and the notation intent (a dotted note or two tied notes) would be stored as written.

The cost of edits was judged higher than the cost of conversion.
An earlier proposal in this direction was withdrawn.

## Consequences

- Insert, delete and time signature changes only shift times or move barlines.
- Import and export must convert between per-measure MNX and per-voice time.
- Layout needs notation rules to split durations.
  The first version splits at barlines only.
  Splits by beat come later, and single notes can override them.
- After an insert, every later measure of that voice changes anyway.
  Content hashes still let unchanged measures and other parts reuse their layouts.
