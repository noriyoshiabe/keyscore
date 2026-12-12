# Keyboard input

This document describes how keyboard input works.
What it says comes later is not implemented yet.
`docs/design.md` describes how the code does it.
The reasons are in `docs/decisions/0009-keyboard-input-model.md` to `0012-key-matching.md`.

In this document, `Ctrl` means the Command key on macOS.
`Alt` means the Option key on macOS.

## Overview

There is no separate input mode.
The cursor is always where the next note goes.
A note is inserted at the cursor, and the later events of the voice move back.

The usual flow is:

1. Type a note value, for example `8` for an eighth note.
   It stays in effect until the next note value.
2. Press note names, for example `C`, `D`, `E`.
   Each note is inserted at the cursor, and the cursor moves on by the note value.

## Status display

A status area shows the input state:

- the note value, or the keys typed so far while a note value is being typed,
- the accidental typed for the next note,
- the keys typed in a field for a time signature, a key signature, a clef or a barline,
- an error when the typed note value is not valid,
- the octave of the current staff,
- whether hold and slur are on.

When slur is on, a dummy slur from the last note shows it.

## Note values

A note value is typed as a sequence of keys.

| Keys | Note value |
| --- | --- |
| `1` | whole |
| `2` | half |
| `4` | quarter |
| `8` | eighth |
| `1` `6` | 16th |
| `3` `2` | 32nd |
| `6` `4` | 64th |
| `1` `2` `8` | 128th |
| `4` `.` | dotted quarter |
| `4` `.` `.` | double dotted quarter |
| `8` `/` `3` | eighth triplet: three in the time of two |
| `1` `6` `/` `5` | 16th quintuplet: five in the time of four |

- The order is: the base value, then dots, then `/` and a tuplet number.
- A tuplet of n fits n notes into the time of the largest power of two below n.
  So `/3` is 3:2, `/5` is 5:4, `/6` is 6:4, `/7` is 7:4 and `/9` is 9:8.
- Typing a digit when no note value is being typed starts a new one.
  The old one stays in effect until the new one is confirmed.
- `Q` starts one too, before the first key, as in `Q` `8`.
  On a tab row the digits type frets, so there `Q` is the only way to type a note value.
  See `docs/tab.md`.
- `Backspace` removes the last typed key.
- `Esc` cancels the typing and keeps the old note value.
- `Enter` confirms the note value without inserting a note.
- A note name key or `Space` confirms the note value and then inserts a note or a rest.
  On a standard row, an accidental key confirms it too, and then waits for the note name.
- If the typed keys are not a note value, for example `3` or `4` `/` `2`, confirming fails.
  The typed keys stay, and the status area shows the error.
  The note name key or `Space` that tried to confirm is ignored.

## Notes and chords

| Keys | Action |
| --- | --- |
| `C` `D` `E` `F` `G` `A` `B` | Insert a note. The key signature and the accidentals before it in the measure decide the alteration. |
| `0` / `-` / `^` before a note name | Insert it with a natural / a flat / a sharp. |
| `Space` | Insert a rest: empty time of the note value. |
| `Shift` + `H` | Turn hold on or off. |
| `Enter` | In hold, finish the chord. |

- A note is inserted when its key goes down, so it can be heard and seen at once.
- While a note name key is down, more note name keys add notes to the same chord.
- When all note name keys are up, the chord is finished and the cursor moves on by the note value.
- In hold, the chord is not finished when the keys go up.
  `Enter` finishes it.
- `Space` while a note name key is down finishes the chord, then inserts a rest.
- Rests are not stored.
  `Space` inserts empty time and moves the later events back, and the layout draws rests in it by the rules of the meter.
  So two quarter rests in a row are drawn as one half rest where the rules allow it.
  Past the end of the piece, `Space` adds the measures that it reaches.
  See `docs/decisions/0036-implicit-rests.md`.
- A finished chord is one undo step.
- Undo while a chord is open takes out the note added last, with its moves by `Up` and `Down`.
  Undo on its only note takes the chord out, as `Esc` does in hold.
  See `docs/decisions/0029-undo-in-an-open-chord.md`.
  On a tab row, undo also brings back a note that a fret replaced, and takes back a move to another string, one at a time.
  See `docs/decisions/0058-undo-steps-in-an-open-chord.md`.
- Key repeat is ignored.
- When the window loses focus, all held keys count as released.

### Accidentals

An accidental key is typed before the note name, as in Dorico.
See `docs/decisions/0059-accidental-keys-and-shift-commands.md`.

- `0` is a natural, `-` is a flat and `^` is a sharp.
  On a US keyboard the sharp is `=`, which is on the same place as `^` on a JIS keyboard.
- The same key twice makes a double flat or a double sharp, as in `^` `^` `F`.
  A third time does nothing.
  Another accidental key takes the place of the one typed.
- The accidental applies to the next note name only.
  In a chord, it applies to the next note added.
- `Esc` and `Backspace` take it back.
  Any other key that is not a note name drops it.
- A natural enters the note without an alteration, whatever the key signature and the accidentals before it.
  So a natural against the key signature is `0` and the note name.
- On a tab row the fret gives the pitch, so `-` and `^` do nothing there, and `0` is a fret.

## Octave

Each staff has an octave.
A note name enters the note in that octave, from C up to B.
The octave does not depend on the notes before.

| Clef | Default octave |
| --- | --- |
| G clef | C4 to B4 |
| C clef | C4 to B4 |
| F clef | C3 to B3 |
| Percussion | C4 to B4 |

`Shift` + `Up` or `Shift` + `Down` moves the octave up or down, and it stays there.
It only changes where the next notes go.
The notes already entered stay, and `Ctrl` + `Up` or `Ctrl` + `Down` moves them by an octave (see "Changing the pitch").

For example, B4, C5, D5 is `B`, `Shift` + `Up`, `C`, `D`.

The notes of an open chord stay too, so a chord can span octaves.
For example, C4, G4, C5 is `C` down, `G` down, `C` up, `Shift` + `Up`, `C` down, then all keys up.

The note names are under the left hand, and the right `Shift` is next to the arrow keys.
So the right hand can move the octave while the left hand holds a chord.
While a chord is open, a note name pressed while `Shift` is down is entered as without `Shift`.
Otherwise `Shift` with a letter is a command, so `Shift` has to be up before the next note.

The octave is part of the editor state.
It is not saved with the document.

## Changing the pitch

| Keys | Action |
| --- | --- |
| `Up` | One semitone up. |
| `Down` | One semitone down. |
| `Ctrl` + `Up` / `Down` | One octave up or down, with the same spelling. |

- These act on the selected notes.
  With no selection, they act on the chord before the cursor.
- While a chord is open, they act on the notes of the chord whose keys are down.
  With no key down, as in hold, they act on the note added last.
- The new spelling uses no accidental if it can.
  Otherwise it uses the natural, then a sharp going up or a flat going down.
  For example, C sharp up is D, and D down is D flat.
- A key to change the spelling, such as C sharp to D flat, comes later.

## Ties and slurs

| Keys | Action |
| --- | --- |
| `T` | Make the chord before the cursor longer by the note value, as if a chord tied to it were entered. |
| `Shift` + `S` | Turn slur on or off. |

- `T` uses the current note value, which can differ from the chord before.
- Tied notes are one event, which the layout writes as tied notes by the rules of the meter.
  So a quarter and `T` with a quarter on beat 1 of 4/4 is drawn as a half note.
  See `docs/decisions/0037-tie-chains.md`.
- Across the edge of a tuplet, `T` enters a new chord with the same pitches, tied to the chord before.
- While slur is on, each new chord is slurred to the one before.
  Consecutive chords share one slur.
- If the new chord has the same pitches as the one before, it makes the chord before longer instead, as `T` does.

## Moving the cursor

| Keys | Action |
| --- | --- |
| `Left` / `Right` | To the previous or next event boundary in the voice. In a gap, each rest that the layout draws counts as an event. |
| `Ctrl` + `Left` / `Right` | To the start of the measure, or of the previous one when the cursor is at a start / to the start of the next measure. |
| `Page Up` / `Page Down` | To the start of the measure that is one window higher / lower than the cursor on the screen. The window scrolls with it, so the cursor keeps its place on the screen as far as the pages allow. |
| `Ctrl` + `Home` / `End` | To the start / the end of the piece. |
| `Alt` + `Up` / `Down` | To the staff above or below, in score order, at the same time. |
| `Shift` + `V` | To the next voice of the staff: 1, 2, 3, 4, then 1. |

`Shift` with `Left` and `Right` is kept for range selection.
The keys to extend the selection, and to choose one note in a chord, are decided with the selection.

`Ctrl` with an arrow does the same as the arrow by a larger unit: a measure instead of an event, and an octave instead of a semitone.
`Alt` with `Up` or `Down` moves between staves, and `Shift` with `Up` or `Down` moves the octave of the next notes.
See `docs/decisions/0028-octave-keys.md`.

- The cursor does not go past the end of the piece.
- After every key, the window scrolls as little as it takes to show the system of the cursor.
  A click or the scroll bar does not bring the cursor back into sight.
  See `docs/decisions/0045-cursor-in-sight.md`.
- `Page Up` and `Page Down` do nothing while a chord is open, as the other cursor keys.
  On a Mac keyboard without these keys, they are `Fn` with `Up` / `Down` and `Left` / `Right`.
- Every staff has four voices, so the cursor can go to any of them.
  An empty voice draws nothing.
  See `docs/decisions/0026-four-voices-per-staff.md`.
- When the staff changes, the voice keeps its number.

## Deleting

| Keys | Action |
| --- | --- |
| `Backspace` | Delete the chord or the drawn rest before the cursor. |
| `Delete` | Delete the chord or the drawn rest after the cursor. |

- Only the current voice changes.
- The later events move forward, and the cursor goes to where the deleted event started.
- In a gap, the rest that the layout draws next to the cursor is taken out, and the later events move forward by its length.
  After the last event of the voice there is nothing to move, so `Backspace` only moves the cursor back over the rest.
- Ties to the deleted chord are removed.
  A slur that starts or ends on it becomes shorter, or is removed when one chord would be left under it.
- While a note value is being typed, `Backspace` removes the last typed key instead.

## Tuplets

A tuplet note value makes a tuplet group.

- The first note of a tuplet value at a place with no group of the same ratio creates a group.
  The group has the length of the notes it replaces: three eighth triplets make a quarter.
  The later events move back by that length at once.
- The next notes with the same ratio fill the group, whatever their base value.
  For example, `1` `6` `/` `3` puts two 16th triplets into the place of one eighth triplet in a 3:2 group.
  They do not move later events.
- When the group is full, the next note starts a new group.
- If the cursor leaves a group before it is full, the rest of the group stays empty.
  The layout draws rests there.
- `Space` with a tuplet value enters a rest in the same way: it starts a group, or leaves a part of the group empty.
  So a group can start with a rest.
- A note without a ratio, or with another ratio, is not entered inside a group.
  Neither is a note longer than the empty part of the group at the cursor.
  The status area says why until the next key.
- Deleting a note in a group leaves its place empty, and the later events do not move.
  Deleting the last note in a group deletes the group, and the later events move forward by its length.
  Deleting a rest in a group only moves the cursor, unless the group has no notes, which is then deleted the same way.
- A group can start anywhere, for example after an eighth note is inserted before it.
  If it crosses a barline, the layout draws its bracket across the barline.
- A different ratio inside a group, such as a triplet inside a triplet, needs nested groups.
  They come later.
- See `docs/decisions/0027-filling-tuplets.md`.

## Time signatures, key signatures, clefs and barlines

| Keys | Action |
| --- | --- |
| `Shift` + `M` | Type a time signature, such as `3` `/` `4`. |
| `Shift` + `K` | Type a key signature by the name of its major key, such as `-` `E` for E flat major. |
| `Shift` + `C` | Type a clef: `G`, `F`, `C` or `P`, and the line as a digit if needed. |
| `Shift` + `B` | Type a barline: `R` regular, `D` double, `F` final. |

These keys open a field in the status area, as the popovers of Dorico do.
See `docs/decisions/0060-fields-for-structure.md`.

- The keys typed show in the field.
  `Enter` confirms it, `Esc` cancels it, and `Backspace` takes back the last key.
- While the field is open, its keys are text, and other commands do not work.
- If the keys are not valid, confirming fails.
  The keys stay, and the status area shows the error.
- An open chord is finished first.
- A time signature has a count from 1 to 99 and a unit of 1, 2, 4, 8, 16, 32 or 64.
- A key signature is the major key from C flat to C sharp.
  The accidental keys go before the note name, as for notes: `0`, `-` and `^`, or `=` on a US keyboard.
- A clef line is counted from the bottom, from 1 to 5.
  Without it, `G` is on line 2, `F` on line 4, and `C` and `P` on line 3.
  So `C` is the alto clef and `C` `4` the tenor clef.

Where they go:

- A time signature and a key signature go to the start of the measure of the cursor, in all parts.
- A clef goes to the time of the cursor, on the staff of the cursor.
  It can be typed on a tab row too, and goes to the five-line staff of the staff.
- A barline is the first one at the cursor or after it: the one before the cursor at the start of a measure, and the one at the end of the measure otherwise.
- A value typed again at the same place takes the place of the old one.
- A value that is already in effect before the place removes the one there.
  For example, 4/4 in a measure after 4/4 removes the time signature there, and `R` removes a double barline.
  At the start of the piece, there is nothing before, so the value there can only be replaced.

The notes stay at their times.
After a new time signature the barlines move, and the notes are written in the new measures.
The time signatures, key signatures and barlines after it keep their measure numbers.

## Other keys

| Keys | Action |
| --- | --- |
| `Esc` | Cancel the note value being typed, or the accidental typed for the next note. In hold, cancel the chord being entered. Otherwise, clear the selection. |
| `Ctrl` + `Z` | Undo. |
| `Ctrl` + `Shift` + `Z` | Redo. |

## Files and windows

Each document has its own window.
See `docs/decisions/0038-file-commands.md`.

| Keys | Action |
| --- | --- |
| `Ctrl` + `N` | Open a new document in a new window. |
| `Ctrl` + `O` | Open a file in a new window. An untitled window with no changes gives its place to it. A file that is already open brings its window forward. |
| `Ctrl` + `S` | Save. A document that has no file yet asks for one. |
| `Ctrl` + `Shift` + `S` | Save as another file. |
| `Ctrl` + `W` | Close the window. |

A save finishes the chord being entered first.
Closing a window with changes asks whether to save them.
See `docs/decisions/0039-ask-before-closing.md`.
The title of the window shows the name of the file, or "Untitled", with `*` when there are changes that are not saved.
