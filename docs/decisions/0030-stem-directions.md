# 0030. Stem directions by voice, and ties and slurs by the stems

Status: accepted.
Date: 2026-11-15.

## Context

Every stem was up, and each note of a chord drew its own stem and flag.
`0026` gave every staff four voices, and said that the stem direction would come from the voice number.
Two voices on one staff could not be read: their stems crossed, and their ties and slurs met between them.

## Decision

- A chord has one stem, from the notehead furthest from the end of the stem, and one flag.
- When more than one voice of a staff is drawn in a measure, voices 1 and 3 have their stems up, and voices 2 and 4 down.
  Voice 1 is drawn in every measure, with rests where it is empty, so any other voice with events in the measure counts.
- With one voice, the note furthest from the middle line decides.
  The stem is down from the middle line up, and a chord as far above the middle line as below has its stem down.
- A stem reaches at least the middle line, so that a note on ledger lines does not have its stem off the staff.
- With one voice, ties and slurs go on the side of the noteheads: below with the stems up, and above with the stems down.
- With more than one voice, they go on the side of the stems, away from the other voice.
- A tie takes the side of the note event where it starts.
- A slur goes below only when every note event under it has its curves below.
  So a slur over mixed stems in one voice goes above them, as Gould advises in "Behind Bars".
  An end of a slur on the side of the stems is placed beyond the end of the stem.

## Alternatives

- Ties and slurs on the side of the noteheads with more than one voice too, as the first text of roadmap step 9 said.
  The tie of voice 1 would then go down into voice 2, and the tie of voice 2 up into voice 1.
- Decide the direction for the whole voice, instead of for each measure.
  A second voice in a few measures would turn the stems of voice 1 up everywhere.
- Decide the side of a slur from its two ends only.
  A slur from a stem up to a stem up over notes with their stems down would cross those stems.
- A chord with notes as far above as below decided by the majority of its notes, as some editors do.
  The rule by the furthest note is simple, and the even case is rare.

## Consequences

- Two voices on a staff can be read, but their noteheads and rests are not moved apart yet.
  Rests of a voice stay on the middle line.
- The pieces of a note over a barline can have different stem directions, when only one of the measures has a second voice.
  The tie between them takes the side of the first piece.
- The ties of a chord all go on one side.
  Splitting them, the upper notes above and the lower below, is still to do.
- Stems are still drawn outside the bounding boxes, so the space between systems holds the down stems of the upper system too.
