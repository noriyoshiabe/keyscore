# 0070. Beams by the beats

Status: accepted.
Date: 2026-12-30.

## Context

Every note shorter than a quarter had its own flag, so the beats could not be seen at a glance.
Keyscore writes durations by rules alone, with no way to force how they are written (`0035`).
Beams need rules of the same kind.
The beat of `0035` does not fit beams as it is: in 5/8 and 7/8 it is one eighth, so no two eighths would be joined.

## Decision

`joinWithBeams` in `core/Beaming.h` decides the beams of a voice in a measure, for `LayoutPlan`.

- Notes are joined by the beat: a quarter in meters of quarters or longer units, and three units in 3/8, 6/8, 9/8 and 12/8.
- Other meters of eighths or shorter units go in twos, and the last three of an odd count together.
  So 4/8 is 2 + 2 and 7/8 is 2 + 2 + 3.
  5/8 is 3 + 2.
- Eighths are joined over two beats, from the start or the middle of 4/4, and in 2/4 and in each half note of 2/2.
  This holds only where the two beats have no dotted eighths, shorter notes or tuplets.
- A measure of 3/4 has one beam only when it is all eighths.
  Otherwise its beats stand apart, because three eighths from the middle of beat 2 would look like 6/8.
- A rest or a note without beams breaks a beam, and so does a barline.
- Where a beam has 32nds or shorter notes, its beams after the first break at each eighth.
- A beam that no neighbor shares is a hook.
  It points to the notes that fill the next longer value together with its note, so the 16th after a dotted eighth points back.
- A tuplet of one beat has its own beam.
  A longer one is joined by the quarters written in it.
  A shorter one is joined to its beat by one beam.
- The beams are not saved, and those of a file are not read.
  MNX says that a reader finds the beams with its own rules when a file does not set `useBeams`.

## Alternatives

- Always join eighths in twos in 4/4.
  Band scores mostly join four, and singers and players are used to it.
- Join three or more eighths of 3/4 wherever they stand together.
  It hides the beats, as above.
- Beams over rests inside a beat.
  Both ways are in use, and breaking at a rest is simpler.
  A setting can choose this later.
- Leave 5/8 and 7/8 without beams until their grouping can be given.
  The usual groups are right for many pieces, and better than flags for the others.

## Consequences

- The beams always show the meter, and follow a change of the time signature.
- A piece with other groups, such as 2 + 3 in 5/8, cannot show them until roadmap step 42.
- A file with its own beams is drawn with those of these rules.
- The key of a measure in the layout cache has the beams.
  The length of the measure is not enough, because 3/4 and 6/8 are as long.
