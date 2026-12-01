# 0035. Split notes and rests to show the beats

Status: accepted.
Date: 2026-12-01.

## Context

`RhythmSpelling` split notes only at barlines and into note values, and filled gaps with the longest rests that fit.
So a note from the middle of a beat could hide the next beat, and 3/4 had half rests.
Roadmap step 10b makes notes tied in every note one event (`0033`), and Keyscore has no way to force how a duration is written.
So the rules alone decide how every note is written, and they must follow common notation.
The default is the classical practice, which Japanese band scores also follow for ties over the middle of a measure.

## Decision

The rules follow Elaine Gould, Behind Bars, as MuseScore does.

- The beat is the unit of the time signature, or three units in 6/8, 9/8 and 12/8.
  Other meters, such as 5/8 and 7/8, have a beat of one unit for now.
- A measure of four beats, such as 4/4 and 12/8, has a middle, which is shown like a barline.
- Notes:
  - A note from a beat to a beat can cross any beat, as a half note from beat 2 of 4/4.
  - A note from a beat to the middle of a beat does not cross the middle of the measure, as a dotted quarter from beat 2 of 4/4.
  - A note from the middle of a beat is split at the next beat.
    Only the quarter of eighth, quarter, eighth in a simple meter keeps across the beat, as long as it does not cross the middle of the measure.
    Japanese band scores write it so.
  - What is left that is not one note value is split into note values, the longest first.
- Rests:
  - A whole rest fills an empty measure.
  - A rest longer than a beat is only half of a measure of four beats in a simple meter, from its start or its middle.
    So 3/4 has no half rests, and beats 2 and 3 of 4/4 are two quarter rests.
  - A rest from a beat is one beat, which is a dotted rest in a compound meter.
  - Inside a beat, a rest is the longest that fits and starts at a multiple of its own length from the start of the beat.
    From the start of a beat of a simple meter it can be dotted, as a dotted eighth rest in 2/4.
- The notes of a tuplet are only split into the note values written in it, for now.

## Alternatives

- Split every note at every beat.
  Half notes on beat 2 of 4/4 and eighth, quarter, eighth are common practice, and splitting them makes scores harder to read.
- Let a note cross the middle of the measure, as many pop scores do.
  Japanese band scores mostly tie over the middle, so the classical rule is the default.
  A setting can choose this later.
- Group 5/8 and 7/8 by their usual beats, such as 3 + 2.
  The grouping differs from piece to piece, and needs a way to give it.

## Consequences

- Every note and rest is written by the same rules, in the layout and in saved files.
- A rhythm that the rules write differently from what was typed cannot be kept as typed.
- Beams, which will show the beats too, are still to come.
