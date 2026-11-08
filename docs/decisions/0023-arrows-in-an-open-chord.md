# 0023. In an open chord, the octave keys leave the chord, and Up and Down move the pressed notes

Status: accepted.
The special rule for the octave keys in an open chord is superseded by 0028, where it becomes the rule everywhere.
Date: 2026-11-08.

## Context

`0010` moves the chord just entered with the octave.
The first version applied the same to a chord that is still open, while its keys are down.
Then a chord could not span octaves: C4, G4 and C5 need the octave to move after C4 and G4 are in the chord, and those notes moved with it.
`Up` and `Down` did nothing in an open chord, so a note in a chord could not get a natural against the key without a selection afterwards.

## Decision

- While a chord is open, `Shift` + `Up` and `Down` move only the octave.
  The notes in the chord stay.
- While a chord is open, `Up` and `Down` move the notes whose keys are down, by a semitone.
  With no key down, they do nothing.
- After the chord is finished, `0010` applies: the chord just entered moves with the octave.
- These changes stay in the undo step of the chord.

For example, C4, G4, C5 is `C` down, `G` down, `C` up, `Shift` + `Up`, `C` down, then all keys up.

## Alternatives

- Move the notes whose keys are down with the octave.
  In the example, `G` is still down when the octave moves, so G4 would become G5.
- Enter such chords only in hold.
  It needs more keys, and the example works without it.

## Consequences

- A chord can span octaves without hold.
- To move a whole chord by an octave, finish it first, then press `Shift` + `Up` or `Down`.
- `ChordState` keeps the IDs of the notes whose keys are down, to find them for `Up` and `Down`.
