# 0019. Reuse measure layouts by a key of what they are built from

Status: accepted.
Date: 2026-11-08.

## Context

The whole layout ran again after every document change.
Measuring and aligning the elements of every measure is the heaviest part of it.
Most changes touch only a few measures, and a resize touches none.
`0015`, `0016` and `0017` made a measure layout depend only on its own content and the context at its start, so a measure layout can be reused.

The question is how to know which measures have changed.
`Document::notify` sends a `ChangeSet`, a range of time.
But some changes reach a measure outside the range.
A clef change at a barline is drawn at the end of the measure before, which the range does not cover.
Every new element that is drawn away from its time would need its own rule to widen the range.

## Decision

- `LayoutPlan` is still built for the whole document on every run.
- For each measure, `LayoutInflater::measureLayoutKey` writes out everything that the measure layout is built from, as a string.
  It has the times from the start of the measure, the IDs, the note values, the barline and time signature, the clef changes, and the staff position of each note.
  The context at the start of the measure, such as the clef, is in the key through these staff positions.
- `MeasureLayoutCache` keeps the measure layouts of the last run by their keys.
  A measure whose key was in the last run reuses that layout.
  Only the other measures are inflated, measured and aligned.
- The keys are compared as strings, not only by their hashes, so two different measures never share a layout by a hash collision.
- Measures with the same key, such as empty measures, each get their own layout, because a layout has one parent and one position.
- The cache keeps only the layouts of the last run.
- The layout does not read the `ChangeSet`.
  The document still notifies its observers, so that the window runs the layout again.

## Alternatives

- Rebuild only the measures in the `ChangeSet`.
  The plan and the keys of the other measures would not be built again.
  But every change that reaches outside its range would need a rule, and a missing rule leaves an old drawing on the screen without any error.
  The saving is small: most edits shift the events after the cursor, and then the range reaches the end of the piece anyway.
- Do both: rebuild the plan in the range, and compare the keys there.
  This has the cost of both, and the gain over the keys alone is only the plan and the keys outside the range.
- Key by the measure number.
  A measure that moves, for example after a whole measure is inserted, could not be reused.
- Keep the layouts of more runs, for undo.
  Undo often brings back the measures of the run before, but not further back, and more runs need a limit on memory.

## Consequences

- Only the changed measures pay for measuring and aligning.
  A resize breaks the lines again without rebuilding any measure.
- The plan, the keys, the line breaking, the justification and the views still run for the whole document.
  If large scores become slow, these are the next to make incremental.
- Every value that a measure layout reads must be in the key.
  When a measure element starts to read something new, `measureLayoutKey` must add it.
- A reused measure layout keeps the spring factor of its last line, so the layout sets it again for every line.
