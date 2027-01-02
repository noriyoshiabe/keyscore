# Keyboard input

This document describes how keyboard input works.
What it says comes later is not implemented yet.
`docs/design.md` describes how the code does it.
The reasons are in `docs/decisions/0009-keyboard-input-model.md` to `0012-key-matching.md`, and the keys of a piano keyboard in `0066-piano-key-map.md` to `0068-piano-keys-by-place.md`.


In this document, `Ctrl` means the Command key on macOS.
`Alt` means the Option key on macOS.

## Overview

There is no separate input mode.
The cursor is always where the next note goes.
A note is inserted at the cursor, and the later events of the voice move back.

The usual flow is:

1. Type a note value, for example `8` for an eighth note.
   It stays in effect until the next note value.
2. Press note keys, for example `A`, `S`, `D` for C, D and E.
   The letter keys are laid out as a piano keyboard (see "Notes and chords").
   Each note is inserted at the cursor, and the cursor moves on by the note value.

## Status display

A status area shows the input state:

- the note value, or the keys typed so far while a note value is being typed,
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
- A note key or `Space` confirms the note value and then inserts a note or a rest.
- If the typed keys are not a note value, for example `3` or `4` `/` `2`, confirming fails.
  The typed keys stay, and the status area shows the error.
  The note key or `Space` that tried to confirm is ignored.

## Notes and chords

The letter keys are laid out as a piano keyboard, as in the musical typing of Logic Pro and the computer keyboard of Ableton Live.
The home row has the white keys, and the row above it the black keys.
See `docs/decisions/0066-piano-key-map.md`.

| Row | Keys | Pitches |
| --- | --- | --- |
| Above | `W` `E` `T` `Y` `U` `O` `P` | C sharp, D sharp, F sharp, G sharp, A sharp, C sharp, D sharp |
| Home | `A` `S` `D` `F` `G` `H` `J` `K` `L` `;` `'` | C, D, E, F, G, A, B, C, D, E, F |

- The keys are named as on a US keyboard.
  They are matched by their place on the keyboard, not by their labels, so `'` is the key labeled `:` on a JIS keyboard.
  See `docs/decisions/0068-piano-keys-by-place.md`.
- `A` is C in the octave of the staff (see "Octave").
  `K` to `'`, `O` and `P` are in the octave above it.
- A key gives a pitch, and the pitch gets its spelling by the rules in "Spelling".
- The other letters are not notes.
  `Q` starts a note value, and `Shift` with a letter is a command.
  The other plain letters do nothing.

| Keys | Action |
| --- | --- |
| Note keys | Insert a note. |
| `Space` | Insert a rest: empty time of the note value. |
| `Shift` + `H` | Turn hold on or off. |
| `Enter` | In hold, finish the chord. |

- A note is inserted when its key goes down, so it can be heard and seen at once.
- While a note key is down, more note keys add notes to the same chord.
- When all note keys are up, the chord is finished and the cursor moves on by the note value.
- In hold, the chord is not finished when the keys go up.
  `Enter` finishes it.
- `Space` while a note key is down finishes the chord, then inserts a rest.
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

### Spelling

A note key gives a pitch, and Keyscore chooses how to write it.
The first of these that fits is used:

1. A spelling that needs no accidental where the note stands, by the key signature and the accidentals before it in the measure.
   So in F major the black key between A and B writes B flat, and after a D flat in the measure, the black key between C and D writes D flat again.
   If two spellings fit, the one of an accidental before it in the measure wins, since the note is likely the same one again.
   So after an E sharp in C major, the F key writes E sharp.
2. A natural, for a white key.
   So the B key in F major writes B with a natural.
3. A sharp, or a flat in a key signature with flats.
   So in C major the black keys write C sharp, D sharp, F sharp, G sharp and A sharp.

Frets on a tab row are spelled by the same rules (`docs/tab.md`).

The spelling of a note already entered can be changed, as `J` does in MuseScore and the commands to respell do in Dorico.
The pitch does not change.
See `docs/decisions/0066-piano-key-map.md`.

| Keys | Action |
| --- | --- |
| `-` | Write the note with the next letter name above, such as C sharp as D flat, and E as F flat. |
| `^` | Write the note with the next letter name below, such as D flat as C sharp, and C as B sharp. |
| `0` | Write the note by the rules above again. |

- They act on the same notes as `Up` and `Down` (see "Changing the pitch"): the selected notes, or else the chord before the cursor.
  While a chord is open, they act on the notes whose keys are down, or on the note added last.
- The notes tied to such a note change with it, so that the ties stay.
- A spelling needs at most a double flat or a double sharp.
  A key that would need more does nothing for that note.
  So pressing `-` again goes on, as E sharp, F, G double flat, and stops there.
- On a US keyboard `^` is `=`, which is on the same place as `^` on a JIS keyboard.
- `0` brings back the spelling that the rules give where the note stands now.
  It also fits notes to a key signature that was changed after they were entered.
- On a tab row `-` and `^` work the same, and change only how the standard staff writes the note.
  The string, the fret and the tab staff stay.
  `0` is a fret there, so a tab row has no key to bring the spelling back.
- Changes of spelling one after another on the same notes join one undo step, as moves of the pitch do.
  A change of spelling after a move of the pitch is an undo step of its own.

## Octave

Each staff has an octave.
`A` enters C of that octave, and the other note keys the pitches from there up to the F above the next C.
The octave does not depend on the notes before.

| Clef | Default octave: `A` to `J` |
| --- | --- |
| G clef | C4 to B4 |
| C clef | C4 to B4 |
| F clef | C3 to B3 |
| Percussion | C4 to B4 |

| Keys | Action |
| --- | --- |
| `<` / `>` | Move the octave down / up. |

`<` and `>` are `Shift` with the keys `,` and `.`, on US and JIS keyboards alike.
`.` without `Shift` is still the dot of a note value.
The arrows act only on notes already entered, and `<` and `>` only on the next notes.
See `docs/decisions/0066-piano-key-map.md`.

The octave stays where it is moved.
It only changes where the next notes go.
The notes already entered stay, and `Ctrl` + `Up` or `Ctrl` + `Down` moves them by an octave (see "Changing the pitch").

For example, B4, C5, D5 from the octave of a G clef is `J`, `K`, `L`, and G5, A5 is `>`, `G`, `H`.

The notes of an open chord stay too, so a chord can span more than the keys reach.
For example, C4, G4, C5 is `A`, `G` and `K` held together, and C4, C6 is `A` down, `>`, `K` down, then all keys up.

The right hand reaches `Shift` with `,` and `.` while the left hand holds notes.
While a chord is open, a note key pressed while `Shift` is down is entered as without `Shift`.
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
  If two spellings need no accidental, the one of an accidental before it in the measure is used, as in "Spelling".
- `-`, `^` and `0` change the spelling without the pitch (see "Spelling").

## Ties and slurs

| Keys | Action |
| --- | --- |
| `Tab` | Make the chord before the cursor longer by the note value, as if a chord tied to it were entered. |
| `Shift` + `S` | Turn slur on or off. |

- `Tab` uses the current note value, which can differ from the chord before.
  See `docs/decisions/0067-tie-on-tab.md`.
- Tied notes are one event, which the layout writes as tied notes by the rules of the meter.
  So a quarter and `Tab` with a quarter on beat 1 of 4/4 is drawn as a half note.
  See `docs/decisions/0037-tie-chains.md`.
- Across the edge of a tuplet, `Tab` enters a new chord with the same pitches, tied to the chord before.
- While slur is on, each new chord is slurred to the one before.
  Consecutive chords share one slur.
- If the new chord has the same pitches as the one before, it makes the chord before longer instead, as `Tab` does.

## Moving the cursor

| Keys | Action |
| --- | --- |
| `Left` / `Right` | To the previous or next event boundary in the voice. In a gap, each rest that the layout draws counts as an event. |
| `Ctrl` + `Left` / `Right` | To the start of the measure, or of the previous one when the cursor is at a start / to the start of the next measure. |
| `Page Up` / `Page Down` | To the start of the measure that is one window higher / lower than the cursor on the screen. The window scrolls with it, so the cursor keeps its place on the screen as far as the pages allow. |
| `Ctrl` + `Home` / `End` | To the start / the end of the piece. |
| `Alt` + `Up` / `Down` | To the row above or below, in score order, at the same time: the other row of a staff with a tab staff (`docs/tab.md`), or else the staff above or below. |
| `Shift` + `V` | To the next voice of the staff: 1, 2, 3, 4, then 1. |

`Shift` with `Left` and `Right` is kept for range selection, and so is `Shift` with `Up` and `Down` on a standard row.
The keys to extend the selection, and to choose one note in a chord, are decided with the selection.

`Ctrl` with an arrow does the same as the arrow by a larger unit: a measure instead of an event, and an octave instead of a semitone.
`Alt` with `Up` or `Down` moves between rows and staves.
The octave of the next notes has its own keys, `<` and `>`.
See `docs/decisions/0028-octave-keys.md` and `0066-piano-key-map.md`.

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
  The accidental keys go before the note name: `0`, `-` and `^`, or `=` on a US keyboard.
  The keys of a field are text, so the letters there are the note names on their labels, not the piano keyboard.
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

## Parts

| Keys | Action |
| --- | --- |
| `Shift` + `P` | Type an instrument, to add a part below the part of the cursor. |
| `Shift` + `O` | The same, above the part of the cursor. |
| `Shift` + `I` | Type an instrument, to change the part of the cursor to it. |
| `Shift` + `N` | Type the notation of the staff of the cursor: `S` a five-line staff, `T` a tab staff or `B` both. |
| `Alt` + `Shift` + `Up` / `Down` | Move the part of the cursor above the part before / below the part after. |
| `Alt` + `Shift` + `Backspace` / `Delete` | Remove the part of the cursor. Both keys do the same. |

The fields work as those for time signatures do.
See `docs/decisions/0079-commands-for-parts.md`.

| Typed | Instrument | Staves |
| --- | --- | --- |
| `G` | Guitar | G clef, and a tab staff |
| `G` `D` | Guitar in drop D | G clef, and a tab staff |
| `B` | Bass with 4 strings | F clef, and a tab staff |
| `B` `5` | Bass with 5 strings | F clef, and a tab staff |
| `V` | Vocals | G clef |
| `K` | Keyboard | G clef and F clef |

- The piece keeps its measures when a part is removed.
  The last part cannot be removed.
- The cursor goes to the new part, at the same time.
- `Shift` + `I` keeps the written pitches of the notes.
  In a new tuning, a note stays on its string if the string plays it, and gets a string again otherwise (`docs/tab.md`).
- A tab staff needs an instrument with strings.
- From a keyboard to an instrument with one staff, the lower staff must be empty.

## Other keys

| Keys | Action |
| --- | --- |
| `Esc` | Cancel the note value being typed. In hold, cancel the chord being entered. Otherwise, clear the selection. |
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
