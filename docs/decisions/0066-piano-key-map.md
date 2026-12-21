# 0066. Lay a piano keyboard over the letter keys

Status: proposed.
Date: 2026-12-18.

## Context

Since `0009`, the letters `C` to `B` enter notes by their names.
In use, this feels awkward: the seven notes are spread over three rows, in no order that the hand can learn, and a sharp or a flat needs a key before the note (`0059`).
`0059` left the keys to a review after roadmap step 16, and named a key map that lays the piano keyboard over the letter keys.

Many music apps let the computer keyboard play notes in the same way.
Logic Pro and Ableton Live both put the white keys from C on the home row, from `A`, and the black keys on the row above, from `W`.
Both move the octave with `Z` and `X`.

## Decision

- The letter keys are a piano keyboard, and the note names on the letters are removed.
  There is no setting to bring them back for now.
- The home row has the white keys: `A` `S` `D` `F` `G` `H` `J` `K` `L` `;` `'` are C, D, E, F, G, A, B, C, D, E, F.
  The row above has the black keys: `W` `E` `T` `Y` `U` `O` `P` are C sharp, D sharp, F sharp, G sharp, A sharp, C sharp, D sharp.
  The names are those of a US keyboard, and the keys are matched by place (`0068`).
- `A` is C in the octave of the staff (`0010`), and the keys from `K` and `O` are in the octave above it.
- A note key gives a pitch.
  Its spelling is the first of these that fits: one that needs no accidental where the note stands, by the key signature and the accidentals before it in the measure; a natural, for a white key; a sharp, or a flat in a key signature with flats.
- Frets are spelled by the same rules, so the accidentals before a note in the measure now count for them too.
  This changes the spelling of frets in `0056`.
- `-`, `^` and `0` no longer come before a note.
  They change the spelling of notes already entered, without the pitch: `-` to the next letter name above, `^` to the next letter name below, and `0` back to the spelling of the rules above.
  They act on the same notes as `Up` and `Down`, and go no further than a double flat or a double sharp.
  On a tab row `-` and `^` work the same, and `0` stays a fret.
- `<` and `>`, which are `Shift` with `,` and `.`, move the octave down and up.
  `Shift` + `Up` and `Down` no longer move the octave (`0028`).
  So the arrows act only on notes already entered: `Up` and `Down` by a semitone, and `Ctrl` + `Up` and `Down` by an octave.
  `<` and `>` act only on the octave of the next notes.
  `Shift` + `Up` and `Down` stay for moving a note to another string on a tab row, and are kept for range selection on a standard row.
- `Q` still starts a note value, and the digits still type it on a standard row.
  `Shift` with a letter is still a command, as in `0059`.
- In an open chord, a note key with `Shift` is still entered as without `Shift`, so `<` and `>` can move the octave while notes are held.

## Alternatives

- The two lower rows, white keys from `Z` and black keys from `S`, as `0059` sketched.
  The home row is where the fingers rest, and users of Logic Pro and Ableton Live know it already.
- Keep the note names, and choose the key map in a setting.
  Every letter would have two meanings, and the documents and the tests would have to cover both.
  A setting can be added later if users ask for it.
- `Z` and `X` for the octave, as Logic Pro and Ableton Live have them.
  They are not tied to a direction by their look, and abechan found them hard to remember.
  `<` and `>` point the way.
- Keep `Shift` + `Up` and `Down` for the octave too.
  Two keys would do one thing, and the arrows would mix the next notes with the notes entered.
- `,` and `.` without `Shift` for the octave.
  `.` is the dot of a note value.
- Keep `-` and `^` before the note, to choose its spelling as it is entered, as `0059` has them.
  Only users who know the score well aim for a spelling before they play the note.
  Most see the spelling after the note is entered, and want to fix it there, as MuseScore and Dorico let them.
  Two keys that both act after the note also never leave a pending state behind.
- Leave out `0`, since `-` and `^` reach every spelling.
  A key that brings back the usual spelling saves counting presses, and fits notes to a key signature that was changed later.
- Spell the black keys by a fixed list in C major, such as E flat and B flat.
  The rule of frets is already built, and `-` gives the other spelling in one key.
  The accidentals of the measure take care of repeated notes, such as B flat after B flat.

## Consequences

- One octave and a fourth is under the hands without moving the octave, and the black keys need no key before them.
- `T` and `R` are on the keyboard rows: `T` is F sharp, and `R` and `I` are the gaps between E and F and between B and C.
  The tie moves to `Tab` (`0067`).
- The plain letters `Z` `X` `C` `V` `B` `N` `M` `R` `I` do nothing for now.
- The editor no longer keeps an accidental typed for the next note.
- `H`, `S` and `K` are note keys, so in an open chord `Shift` + `H`, `S` and `K` enter notes instead of their commands.
  The rule for an open chord is still needed, since `Shift` may still be down after `<` or `>`.
  These commands are rarely needed while notes are held.
- The field of a key signature (`0060`) still takes note names, because its keys are text.
- The user documents, such as `README.md`, list the new keys.
