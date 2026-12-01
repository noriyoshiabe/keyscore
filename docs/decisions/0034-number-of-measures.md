# 0034. Keep the number of measures in the document

Status: accepted.
Date: 2026-12-01.

## Context

The number of measures was found from the events: the measure where the last event or clef ends.
Roadmap step 10b stops storing rests, so the empty time that `Space` enters at the end of a voice leaves nothing behind.
Empty measures at the end of an MNX file were lost on reading for the same reason.

## Decision

- `Document` keeps a minimum number of measures.
  `Document::measureCount` is the minimum, or more when the events or clefs reach further.
  So a note pushed past the end is never cut off.
- A new document has one measure.
  `DocumentParser` sets the minimum to the number of measures in the MNX file.
- Entering time past the end makes the minimum larger.
  Only structure editing (roadmap step 15) makes it smaller.
- The number is kept in measures, not in time.
  A change of time signature keeps the number of measures, and moves the end of the piece.

## Alternatives

- Keep the end of the piece as a time.
  A change of time signature would add or remove measures at the end, and leave a part of a measure that has to be rounded.
  The number of measures that the user sees is the more natural thing to keep.
- Make the minimum follow the events after every change.
  A delete at the end would then take away measures that the user made.

## Consequences

- Empty measures at the end of a piece are kept, and saved.
- Deleting the last notes leaves their measures empty.
