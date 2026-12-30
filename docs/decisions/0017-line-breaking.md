# 0017. Break lines greedily and stretch the springs

Status: accepted.
Superseded in part by 0075: the distances between the notes stretch, not only the free space.
Date: 2026-11-08.

## Context

All measures stood in one row.
A score needs lines that fill the page width, and an editor also wants a horizontal view in one row.
Roadmap step 6 will cache measure layouts, so breaking and stretching must not change what a measure layout is built from.

## Decision

- `LineBreaker` takes the natural width of each measure, the width of the system header when a line starts with each measure, and the line width.
  It fills each line in turn with the measures that fit, and returns the first measure of each line.
- A measure wider than the line still gets a line of its own.
- Every line but the last is stretched to the line width.
  The last line keeps its natural spacing, as engravers do.
- Only the springs stretch.
  Each column of a measure has margins and springs, and only the springs come from the durations.
  All springs of a line are multiplied by one factor k.
  The width of a measure grows by its spring length S for each unit of k, so a line of natural width W becomes T wide at k = 1 + (T - W) / S.
  A line that is too wide shrinks the same way, down to k = 0.
- A measure layout keeps its natural spacing and can be placed again with another factor.
  So a cached measure can go into any line.
- An infinite line width gives one line that is not stretched.
  This is the horizontal view, and it needs no mode of its own.
- A tie over a line break is written in two halves.
  The first ends at the end of its line, and the second starts after the header of the next line.

## Alternatives

- Break lines by the total badness of all lines, as TeX breaks paragraphs.
  The lines would be more even, but a change near the start could move every break after it.
  A greedy breaker keeps the lines before a change as they were, which suits an editor.
  It can be replaced later behind the same input and output.
- Stretch the margins as well as the springs.
  Clefs and barlines would move away from the notes they belong to.
- Stretch the last line too.
  A short last line would have very wide spacing.

## Consequences

- The spacing of a measure depends on its line, through one number.
- The breaker does not look ahead, so a line can end up much shorter than the others.
- Key changes that need a second measure width, as `0016` explains, will need a second input to the breaker.
