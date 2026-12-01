# 0031. Write voices in measures with `RhythmSpelling`

Status: accepted.
Date: 2026-12-01.

## Context

`LayoutPlan` held the rules that turn the events of a voice into written notes and rests.
It split a note at barlines and into note values, tied the pieces, and filled gaps with rests.
Saving to MNX needs the same rules, because MNX stores each measure as it is written (roadmap step 10a).
Reading MNX will need them too, to join the pieces that saving wrote back into one event (roadmap step 10b).
The writer and the reader should not depend on a class of the layout for this.

## Decision

- `core/RhythmSpelling.h` holds the rules.
  The name follows "rhythm spelling", the usual term, and `PitchSpelling`.
- `spellVoice` gives the written pieces of a voice for each measure, in order of time.
  A piece has its time, its note value, its note event, and whether it is tied to the next piece.
  A rest that fills a gap has no note event.
- Whether a measure without events is filled with rests is given by the caller.
  `LayoutPlan` fills every measure of the first voice only.
- `LayoutPlan` only sorts the pieces into its plans, and adds the context: clefs, keys, time signatures and barlines.

## Alternatives

- Let the writer use `LayoutPlan`.
  It already has the pieces, but saving would then depend on the layout, and the plan carries what saving does not need.
- Give the writer its own rules.
  A saved file could then differ from what is drawn, and the reader could not join what the writer split.

## Consequences

- The layout, saving and reading write a voice the same way.
- A change to the rules, such as the split by beat in roadmap step 10b, changes the drawing and the saved files together.
