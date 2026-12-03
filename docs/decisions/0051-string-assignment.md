# 0051. Choose a string for a note entered by pitch, and keep it

Status: proposed. Under discussion in the project, not agreed yet.
Date: 2026-12-03.

## Context

A note entered by pitch on a standard row has no string and fret, but a `both` staff must show it on the tab staff.
The same pitch can be played on up to six strings of a guitar.

## Decision

- A note entered by pitch gets a string and a fret when it is entered, and keeps them.
- For a chord, every way to put its notes on different strings is tried, and the cheapest wins.
  The cost prefers a small span of frets, frets near the hand position, and low frets.
  Open strings cost nothing and do not count for the span.
- The hand position is the middle of the fretted notes of the note event before, in the same voice, or fret 0 at the start.
- When `Up` or `Down` changes the pitch, the note keeps its string if the new fret is on it, and is chosen again otherwise.
- A note that no string can play gets no tab position.
- To fix a choice, the user moves the note to another string with the same pitch, and the fret follows, as a string number does in LilyPond.
  `docs/tab.md` has the keys.

## Alternatives

- Choose the strings again in the layout on every change.
  Notes the user did not touch could move to other strings.
- Always the lowest fret.
  Melodies high on the neck would jump between strings and open strings.
- Fix a choice by typing the fret again.
  The user thinks of where to play the note, which is the string, and the fret follows from it.
- A full search over the whole voice for the easiest fingering.
  It is slow, and it would also move notes already entered.

## Consequences

- The tab staff of a score entered by pitch looks playable in most cases, and the user fixes the rest by hand.
- The cost weights are found by trying them by hand in step 14.
  They are tuning, not design, so they can change later without a new record.
- A chord with more notes than strings gets tab positions for as many notes as there are strings, and none for the rest.
