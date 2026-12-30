# 0072. Only the number for a tuplet with its own beam

Status: accepted.
Date: 2026-12-30.

## Context

Every tuplet had a bracket above its notes.
Now a beam often joins the same notes (`0070`), and a bracket over it says the same thing twice.
A tab staff had no brackets, so its triplets could not be told from eighths.

## Decision

- When one beam joins all notes of a tuplet and no other note, only the number is drawn, over or under the middle of the beam.
- The number stands outside the staff, on the side of the beam.
  On a tab staff, a number between the lines could be read as a fret.
- Every other tuplet keeps its bracket above the notes.
  That is one with a rest, a quarter or a barline in it, or one that shares the beam of its beat.
- The rows of a tab staff follow the same rules, in `both` too, because players read that row alone.
  When the tab staff leaves a note of the tuplet out, the tuplet has a bracket there.

## Alternatives

- Brackets on every tuplet.
  It is clear but crowded, and most scores leave them out at beams.
- The number next to the beam, between the staff lines.
  It is closer to its beam, but harder to read.

## Consequences

- On a tab staff, a number can stand some staff spaces away from a beam that is in the middle of the strings.
