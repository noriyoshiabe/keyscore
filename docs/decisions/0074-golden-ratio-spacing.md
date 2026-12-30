# 0074. Space notes by the golden ratio

Status: accepted.
Superseded in part by 0075: stretched lines keep the golden ratio too.
Date: 2026-12-30.

## Context

The space after a note grew with its duration, but the width of the notehead and the accidentals was added to it.
So the distances of 16ths and eighths differed little, and the eye could not tell them apart by their spacing.
An accidental widened the distance before its note, even where there was room for it.
The largest space of all elements in a column was used, so a whole note against eighths widened the distance after the first eighth only.

## Decision

- The distance from a notehead to the next one is 1.9 staff spaces for a 16th, and each doubling of the duration multiplies it by the golden ratio, about 1.618.
  Dotted notes and tuplets follow the same formula: `1.9 * phi ^ log2(16 * duration)`.
- The shortest note or rest that sounds at a column, in any voice or part, sets the distance.
  Where the next column comes before that note ends, as with a triplet against eighths, the column gets a share of the distance in proportion to the time.
- Accidentals, dots and flags stand inside the distance.
  They widen it only when they do not fit.
- The minimum gap of `0073` stays.
  It sets the distance of 32nds and shorter notes, whose noteheads do not fit in the formula.

## Alternatives

- A ratio of about 1.4, as in Dorico.
  Eighths and 16ths are still hard to tell apart.
- Add a fixed space for each doubling, as LilyPond does.
  Long notes take less room, but the difference between them gets relatively smaller.
- Add the width of accidentals to every distance.
  A run of even notes with some accidentals would look uneven.

## Consequences

- The rhythm can be read from the spacing, and even notes stand evenly.
- Long notes take more room, so a line holds fewer measures.
- Justifying a line stretches only the springs, not the noteheads and accidentals (`0017`).
  So in a stretched line, the distances are not exactly in the golden ratio, and an accidental still changes them a little.
