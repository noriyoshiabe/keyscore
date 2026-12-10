# 0029. Undo in an open chord takes out the note added last

Status: accepted.
Superseded in part by 0058: undo takes back the last step, which can also bring back a note that a fret replaced, or take back a move to another string.
Date: 2026-11-15.

## Context

A chord is one undo step (see `0009`).
Undo while the chord was open finished it, then took the whole chord out.
In hold, a chord is built one note at a time, and each note is checked as it is entered.
A wrong note is usually the one just entered.
Undo then took out all the notes before it too, and the chord had to be entered again.

## Decision

- While a chord is open, undo takes out the note added last.
  Its moves by `Up` and `Down` go with it.
  The moves of the notes before it stay.
- Undo on the only note of the chord takes the chord out, as `Esc` does in hold.
  Hold stays on.
- After undo, `Up` and `Down` with no key down move the note that is now last.
- The same rule applies when the keys are down, without hold.
  The note taken out no longer counts as pressed, and the chord is finished when the keys still down are up.
- A finished chord stays one undo step, in hold or not.
- Redo in an open chord still does nothing.
  The notes taken out are not kept for it.

## Alternatives

- Keep undo of the whole chord, and leave `Esc` as the only way back in hold.
  It cannot fix one wrong note.
- Make each note of a chord its own undo step, also after the chord is finished.
  A chord entered with the keys down at once would then need several undos.
  The chord is entered as one thing, so it should be undone as one.
- Use the rule only in hold.
  Undo with note keys down is rare and hard to press, and one rule is simpler to remember.
- Undo the moves by `Up` and `Down` one at a time before the note.
  The moves are part of entering that note, and the arrows can move it again.

## Consequences

- A wrong note in hold is fixed with one undo, without entering the chord again.
- The undo stack does not change while the chord is open.
  `ChordCommand` takes the note out itself, as it adds notes and moves them.
- Redo cannot bring back a note taken out of an open chord.
