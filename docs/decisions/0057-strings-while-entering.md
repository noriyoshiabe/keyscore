# 0057. Choose the strings of an open chord again on every change, and look past open strings for the hand

Status: accepted.
Date: 2026-12-10.

## Context

`0051` gives a note entered by pitch a string when it is entered, and keeps it.
Notes are entered one at a time, even in a chord, so the strings of a chord are not known when its first note is entered.
A chord can also mix notes entered by pitch and by fret, and notes moved to another string by hand.

`0051` takes the hand position from the note event before.
A note event with only open strings has no fretted note to take it from.

## Decision

- While a chord is open, its strings are chosen again whenever a note is added, taken out or moved.
  Notes entered by fret, tied from the chord before, or moved to a string by hand keep their strings, and the others are put around them.
  When the chord is finished, its strings stay, as `0051` says.
- The hand position is the middle of the fretted notes of the last note event before, in the same voice, that has a fretted note.
  With none, it is fret 0.
- A pitch move keeps the string of a note if the string plays the new pitch, as `0051` says, also for a note entered by fret.
  In an open chord, a note that cannot keep its string is chosen again with the others.
- A part that gets a tuning gives strings to the notes it has, in order of time.
  For now only the debug key of the notation gives a tuning.

## Alternatives

- Choose the string of each note when it is added, and keep it.
  The first note of a chord would take the string that the chord needs for another note, such as C on the A string before an A that only that string plays well.
- Take the hand position from the note event right before, and fret 0 when it has only open strings.
  A melody at the seventh fret would jump to the first position after every open string.
- Leave notes without strings when a part gets a tuning.
  The tab staff would show only rests for a score entered before.

## Consequences

- A chord entered by pitch gets the same strings in whatever order its notes are typed.
- A note fixed by hand in an open chord stays where it was put, and the others move around it.
- The cost of `0051` runs over the whole chord on every key, which is fast for the strings of a guitar or a bass.
