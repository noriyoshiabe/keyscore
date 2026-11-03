# 0015. Fill tuplet groups by ratio, and let them cross barlines

Status: accepted.
Date: 2026-11-03.

## Context

`0011` stores tuplets as groups and says the next notes fill a group.
`docs/input.md` said only notes of the same tuplet value fill it.
Then two 16th triplets could not take the place of one eighth triplet.
Insert also moves groups to any time, so a group can start off the beat or cross a barline.

## Decision

- A note fills a group when its tuplet ratio is the same as the group's, whatever its base value.
  Two 16th triplets in an eighth triplet group stay in that group, under one bracket.
- Only a different ratio inside a group needs a nested group.
  Nested groups come later.
- A group can start at any time.
- A group that crosses a barline stays one group.
  The layout draws its bracket across the barline.

## Alternatives

- Fill only with the same tuplet value.
  Mixed values under one bracket are common, and this would need nested groups for them.
- Split a group at a barline, or refuse the insert that moves it there.
  A group cannot be split into valid parts, and refusing would break insert.
  A bracket across the barline is readable, and fits the fallback rule of `0003`.

## Consequences

- Insert never has to reject a note because of a group.
- The layout must draw a bracket that spans two measures, and later two lines.
- Ordinary notes that end up off the beat are split with ties by the layout (roadmap step 4).
  Groups are never split.
