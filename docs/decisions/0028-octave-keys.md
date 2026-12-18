# 0028. Set the octave before a note, move entered notes by octave with Ctrl, and move between staves with Alt

Status: accepted.
Superseded in part by 0066: `<` and `>` move the octave of the next notes, instead of `Shift` + `Up` and `Down`.
Date: 2026-11-08.

## Context

`0010` lets `Shift` + `Up` and `Down` do two things: move the octave of the staff for the next notes, and move the chord just entered with it.
`0023` made an exception for an open chord, where only the octave moves.
In use, setting the octave after a note felt backwards.
To enter C5 from octave 4, `Shift` + `Up` then `C` is more natural than `C` then `Shift` + `Up`.
An octave per staff makes the pitch of each key known in advance, so setting it before the note fits.
Correcting a note after it is entered is still needed, and by a semitone it is common.

MuseScore and Sibelius move entered notes by an octave with `Ctrl` + `Up` and `Down`.
`0009` gave those keys to moving between staves.

## Decision

- `Shift` + `Up` and `Down` move only the octave that the next notes are entered in.
  They never move notes.
- `Up` and `Down` move the selected notes, or the chord before the cursor, by a semitone, as before.
- `Ctrl` + `Up` and `Down` move the same notes by an octave, with the same spelling.
- In an open chord, `Up` and `Down` and `Ctrl` + `Up` and `Down` act on the notes whose keys are down.
  With no key down, as in hold, they act on the note added last, so a note can be fixed right after it is entered.
- `Alt` + `Up` and `Down` move the cursor to the staff above or below.
- So `Ctrl` with an arrow always does the same as the arrow by a larger unit: a measure instead of an event, and an octave instead of a semitone.
- Keys to choose one note in a chord and to extend a range selection are decided with the selection.

## Alternatives

- Keep `Shift` + `Up` and `Down` moving the chord just entered (`0010`).
  It mixes a setting for the future with a correction of the past in one key, and needs the idea of a chord that was just entered.
- Keep `Ctrl` + `Up` and `Down` for staves, and correct octaves with `Alt` + `Up` and `Down`.
  It keeps `Ctrl` for every larger move of the cursor.
  But users of other editors expect `Ctrl` for octaves, and correcting octaves is more frequent in input than moving between staves.

## Consequences

- The editor no longer remembers the chord just entered.
- A chord can span octaves without a special rule for open chords.
- Moves between staves and moves across time use different modifiers, `Alt` and `Ctrl`.
- `Alt` + `Up` and `Down` are no longer free for choosing a note in a chord.
