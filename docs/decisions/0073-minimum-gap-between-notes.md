# 0073. A minimum gap after every note

Status: accepted.
Superseded in part by 0075: the space after a note is the larger of the two when the columns are placed.
Date: 2026-12-30.

## Context

The space after a note came only from its spring, which follows its duration.
So 64ths and 128ths stood closer than their noteheads can be told apart, and a flag could touch the next note (`0062`).
A line that is too wide for the page can also shrink its springs to nothing.

## Decision

- A note event and a rest keep 0.5 staff spaces after them that do not stretch or shrink.
  It is the right margin of their column.
- This gap is a part of the space that the duration gives, and the spring has the rest.
  So notes down to a 32nd stand as far apart as before in a line that is not stretched, and only shorter notes move apart.

## Alternatives

- Add the gap to the space of the duration.
  Every line would become wider, and the ratio between long and short notes flatter.
- Take the larger of the spring and the gap when the columns are placed.
  The width would no longer grow evenly with the spring factor, which `SystemLayout::justify` relies on.

## Consequences

- Short notes and their flags stay apart, whatever the width of the line.
- The ledger lines of two neighboring notes need more than this gap, and still touch on 16ths and shorter notes.
  This is in roadmap step 26.
