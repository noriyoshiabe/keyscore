# 0048. Keep the pitch, and add a string and a fret to notes

Status: proposed. Under discussion in the project, not agreed yet.
Date: 2026-12-03.

## Context

Tablature needs a string and a fret for each note, and a tuning to read them.
The model stores the pitch of each note.
A tab staff could be a staff of its own that stores frets, or the same notes could carry both.
MNX added tablature in late 2026: a note has `pitch` and an optional `tab` with `string` and `fret`, and a part measure has `stringConfigs`, the sounding pitch of each string from the top string down.

## Decision

- The pitch stays the main data of a note.
  A `Note` gets an optional tab position: a string, numbered from 1 for the highest string, and a fret.
- A `Part` gets an optional tuning: the written pitch of each string, from string 1 down.
- A `Part` gets a transposition, so that a guitar or a bass is written an octave above how it sounds.
  Only an octave down is needed for now.
- A note entered by fret gets its pitch from the tuning.
  A note entered by pitch gets its tab position by `0051`.
- The writer saves `tab`, `stringConfigs` in the first measure, and the part `transposition`, as MNX defines them.
  The MNX commit in `cmake/Resources.cmake` moves to one with these.
- A note that no string can play has no tab position, and draws nothing on a tab staff, as MNX says for a note without `tab`.

## Alternatives

- Store only the string and the fret, and work out the pitch.
  The standard staff, the spelling, the key and the playback all need the pitch, so it would be worked out everywhere.
  MNX also requires a pitch on every note.
- Store only the pitch, and work out the string and the fret when drawing.
  The same pitch can be played on several strings, and the choice is part of what a band score says.
  A layout that chooses again after every change could move notes the user did not touch.
- Store the tuning on each staff.
  MNX keeps it on the part, and a part with two staves of one guitar is not a case that band scores need.

## Consequences

- Standard and tab staves always agree, because they draw the same notes.
- A change of pitch must keep the tab position valid: `0051` says how.
- A change of tuning leaves the tab positions as they are, and some may then play other pitches.
  What a tuning change does to the notes is decided when there is a command for it.
- Files from other programs without `tab` open with no tab positions, and show an empty tab staff until the notes get positions.
