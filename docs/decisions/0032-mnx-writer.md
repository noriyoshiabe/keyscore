# 0032. Save MNX as the layout writes it

Status: accepted.
Date: 2026-12-01.

## Context

Roadmap step 10a saves a `Document` to MNX.
A `Document` stores each voice by time (`0001`), and MNX stores each measure as it is written.
So a note over a barline, a gap, a voice that is empty in a measure, and a tuplet over a barline all need a choice.
Keyscore aims at scores in common notation, such as band scores, so a saved file should also look right in other programs.

## Decision

- `DocumentWriter` writes each voice in measures with `spellVoice` (see `0031`), as the layout draws it.
  A note over a barline is written as tied notes.
- The rests that the layout draws in gaps are written as rests, so other programs show them too.
  A rest that fills an empty measure is a `fullMeasure` sequence, because the whole rest stands for the measure whatever the time signature.
- The sequences of a staff go in order of its voices, with an empty sequence for each voice before.
  `DocumentParser` already puts the sequences into voices in order, so it needs no voice names.
- IDs are written only on the events and notes that a slur or a tie ends on.
  They are numbered in the order they are referred to, so a document is always saved the same.
  The IDs of the document are random, and would change the file on every save.
- A tie is written only to an event that starts where the note ends, as the layout draws it.
- A tuplet over a barline is written as one tuplet in each measure, because a tuplet in MNX lies in one measure.
  The parts are read back as separate tuplets.
- `DocumentParser` and `DocumentWriter` read and write the staves of a part, so a part with more than one staff is not lost.

## Alternatives

- Write the gaps as `space`.
  The document would read back as it was, but other programs would show nothing there.
  Roadmap step 10b reads the rests back as gaps instead.
- Mark the pieces of a note, the rests that fill gaps and the parts of a tuplet in vendor data (`_x`), and join them on reading.
  The file would only read back right in Keyscore, and vendor data is kept for what MNX cannot say at all, such as tablature.
  Other programs split tuplets at barlines in the same way: Sibelius needs a plug-in for tuplets over barlines, and MuseScore has none.
- Write voice names in the sequences, and read them.
  Files from other programs name voices freely, so the reader would still need a rule for names it does not know.

## Consequences

- A saved file looks in other programs as it looks in Keyscore.
- Until roadmap step 10b, a note over a barline reads back as tied notes, and a rest that filled a gap reads back as a rest in the document.
  They draw the same, and are saved the same.
- A tuplet over a barline reads back as two tuplets, with two brackets.
- A change to `RhythmSpelling` changes the saved files.
