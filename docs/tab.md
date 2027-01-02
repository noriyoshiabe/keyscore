# Tablature

This document describes how tablature works.
It is the design from roadmap step 13.
Roadmap step 14a reads and saves the model, step 14b draws it, and step 14c enters it.
Roadmap step 14 builds the first version, and the sections say what comes later.
The reasons are in `docs/decisions/0048-tab-positions-on-notes.md` to `0051-string-assignment.md`, `0056-details-of-fret-input.md` and `0057-strings-while-entering.md`.

In this document, `Ctrl` means the Command key on macOS, and `Alt` means the Option key.

## Goal

Keyscore aims to write everything that a printed band score uses for guitar and bass.
A band score shows a guitar and a bass as a standard staff with a tab staff under it.

## Model

- The pitch of a note stays the main data.
  A note can also have a tab position: a string and a fret.
- Strings are numbered from 1, the highest string, as in MNX.
- A part has a tuning: the pitch of each string, from string 1 down.
  A part without a tuning has no tablature.
- The tuning is in written pitch, as notes are.
  A guitar and a bass sound an octave lower than written, so their part has a transposition of an octave down.
- A note whose pitch the tuning cannot reach has no tab position, and the tab staff shows nothing for it.

| Preset | Strings, from 1 | Transposition |
| --- | --- | --- |
| Guitar | E5 B4 G4 D4 A3 E3 (sounds E4 to E2) | octave down |
| Guitar, drop D | E5 B4 G4 D4 A3 D3 | octave down |
| Bass, 4 strings | G3 D3 A2 E2 (sounds G2 to E1) | octave down |
| Bass, 5 strings | G3 D3 A2 E2 B1 | octave down |

The highest fret is 24.
Tunings a half step or a whole step down, tunings typed by the user and a capo come in roadmap step 25.

## Staves

Each staff has a notation: `standard`, `tab` or `both`.

- `standard` draws a five-line staff, as now.
- `tab` draws a tab staff alone.
- `both` draws a standard staff and a tab staff under it, from the same voices.
  They always agree, because there is only one set of notes.
- A staff of a part with a tuning can be `tab` or `both`.
  `Shift` + `I` gives a part an instrument with a tuning, and `Shift` + `N` changes the notation of a staff (`docs/input.md`).

The rows of a staff are the staves that it draws: one for `standard` and `tab`, two for `both`.

## Drawing

- A tab staff has one line for each string, with string 1 at the top.
  Its lines are 1.5 staff spaces apart, farther than those of a five-line staff.
- It starts each system with the tab clef, in the serif style of Bravura: `4stringTabClefSerif` for four strings or fewer, and `6stringTabClefSerif` for more.
  SMuFL has no clefs for other numbers of lines, and the clef for six lines fits five lines as well.
- The tab clef is centered on the clef of the five-line staff above.
- It draws no key signature.
- It draws the time signature, in `both` too.
- A fret is a number on the line of its string, centered under the notehead of the note event, with the line cut out behind it.
  The digits are the fingering digits of SMuFL.
- The notes of all voices go on the same tab staff.
- The tab staff draws the rhythm, in `both` too.
  Players in bands mostly read the tab staff, not the standard staff.
  - A quarter note and shorter have a stem, with flags or beams.
    The beams join the same notes as on the five-line staff (`docs/decisions/0070-beams-by-the-beats.md`).
    A note without a tab position breaks a beam, as a rest does, because the tab staff shows nothing for it.
  - The stem stands on the middle of the frets, as LilyPond draws it.
    It goes up or down by the rules of the five-line staff, on the lines of the tab staff: by the fret furthest from the middle, or by the voice when the staff has more than one.
    It starts outside the outer fret on its side, and does not cross the frets of a chord.
  - A half note draws its fret in a circle, with a stem.
  - A whole note draws its fret in a circle, without a stem.
  - Dots go after the fret.
  - Rests are drawn as on the standard staff, in the middle of the tab staff.
    The whole rest hangs from the line above the middle, and the half rest stands on the middle line, or on the line below the middle when the number of strings is even.
    So the two rests differ on a staff with no middle line too.
- A tied note, such as a piece of a note that crosses a barline, draws its fret again, without parentheses.
- Settings will switch these: a tab staff without rhythm in `both`, tied frets in parentheses, a half note with a double stem instead of a circle, as many scores outside Japan and LilyPond do, and the sans-serif tab clefs of SMuFL.
  The defaults are the Japanese style above.
  The settings come later.
- In `both`, a bracket at the start of each system joins the two rows, and the barlines go through both (`docs/decisions/0077-start-of-a-system.md`).
- Tuplets have their numbers and brackets on the tab staff too (`docs/decisions/0072-tuplet-numbers-at-beams.md`).

## Input

There are two ways to enter notes, and both work on the same notes.

- By pitch, on a standard row, as in `docs/input.md`.
  The note gets a string and a fret by itself.
  See "String assignment".
- By fret, on a tab row.

### Rows

| Keys | Action |
| --- | --- |
| `Alt` + `Up` / `Down` | To the row above or below, as in `docs/input.md`. In `both`, the tab row is below the standard row, so `Alt` + `Down` goes from the standard row to the tab row, and on to the first row of the staff below. |

`Tab` is the tie, as in `docs/input.md`.
See `docs/decisions/0067-tie-on-tab.md`.

The cursor of a tab row also has a string.
It is shown by the line of that string drawn in the color of the cursor, in the measures from the chord before the cursor to the cursor.
The keys that act on a note of the string, such as `Shift` + `Up`, act on the chord before the cursor, as on a standard row.

### Frets

On a tab row, the digit keys type frets instead of note values.

| Keys | Action |
| --- | --- |
| `Up` / `Down` | The string above or below. |
| `0` to `9` | Type a fret on the string of the cursor. |
| `Q` then `0` to `9` | Type a note value, as the digits do on a standard row. |
| `Shift` + `H` | Turn hold on or off, as on a standard row. |
| `Enter` | In hold, finish the chord. |
| `Space` | Insert a rest, as on a standard row. |

- `Q` starts a note value on every row, and the digits, `.` and `/` after it are typed as in `docs/input.md`.
  For example, `Q` `1` `6` is a 16th, and `Q` `8` `/` `3` is an eighth triplet.
  The note value is confirmed and cancelled as in `docs/input.md`, and the next digit after that is a fret again.
- On a standard row the plain digits still type note values.
  So `Q` and the digits always mean a note value, and a user who learns only that is never wrong.
- Since `Tab` makes the chord before longer, note values change less often than notes are entered, so a key before them costs little.
- A fret is typed as one or two digits.
  `0` and `3` to `9` are a fret at once.
  After `1`, the fret waits for the next key: a digit makes it 10 to 19, and any other key makes it 1 and is then done as usual.
  After `2`, a digit makes it 20 to 29, and any other key makes it 2.
  So two frets 1 and 2 in a row on one string need `Enter` between them.
  `Right` would confirm the fret too, but then move the cursor on.
  `Enter` only confirms the waiting fret.
  In hold, it confirms the fret and finishes the chord, as it does after any fret.
  `Up` and `Down` confirm it too, so moving to the next string of a chord needs no extra key.
  `Esc` and `Backspace` take back the waiting digit, and do nothing else.
  The status area shows the waiting digit.
- When the fret is known, the note is inserted at the cursor with the pitch of the string and the fret, and the cursor moves on by the note value.
- The pitch is spelled as a note key spells it, by "Spelling" in `docs/input.md`.
  `-` and `^` change the spelling afterwards, as there.
  In F major, the fret that gives A sharp or B flat writes B flat, and the open B string writes B with a natural.
  The accidentals before it in the measure count too.
- In hold, each fret adds a note to the open chord, and `Up` and `Down` change the string in between.
  A fret on a string that already has a note in the chord replaces that note.
- A fret past 24, such as `2` `5`, is refused, and the status area says why until the next key.

### Changing notes

- On a standard row, `Up` and `Down` change the pitch as in `docs/input.md`.
  The note keeps its string if the new fret is on it, and gets a new string and fret by the string assignment otherwise.
- A note is moved to another string with the same pitch, as a string number does in LilyPond.
  The fret follows from the string.

| Keys | Action |
| --- | --- |
| `Shift` + `Up` / `Down` | On a tab row, move the note on the string of the cursor to the next string above or below that can play its pitch. The cursor goes with it. |

- The note is the one on the string of the cursor in the chord before the cursor, or in the open chord.
  So the usual way to fix a fret is `Alt` + `Down` to the tab row, `Up` or `Down` to its string, then `Shift` + `Up` or `Down`.
- A string that another note of the chord uses is skipped.
  If no string is left, nothing changes, and the status area says why.
- `Shift` + `Up` and `Down` do this on a tab row only.
  `<` and `>` move the octave of the next notes on every row.
- A moved note keeps its new string.
  The next notes entered by pitch start from its hand position.
- A key to change the fret of an entered note on the same string comes later.

## String assignment

A note entered by pitch gets a string and a fret when it is entered, and keeps them.
They do not change when other notes change.

- For a chord, every way to put its notes on different strings is tried, and the cheapest one wins.
- The cost prefers a small span between the lowest and the highest fretted note, frets near the hand position, and low frets.
  Open strings cost nothing, and do not count for the span.
- The hand position is the middle of the fretted notes of the note event before, in the same voice.
  A note event with only open strings leaves the hand where it was, so the one before it counts.
  At the start, it is fret 0.
- A note that no string can play gets no tab position.
- While a chord is open, its strings are chosen again whenever a note is added, taken out or moved.
  A note entered by fret keeps its string, and so does a note tied from the chord before, as `Tab` enters it.
- A part that gets a tuning gives strings to the notes that it has.
- With another tuning, a note stays on its string if the string plays its pitch, and gets a string again otherwise (`docs/decisions/0079-commands-for-parts.md`).

## Saving

- A tab position is saved as `tab` on the MNX note: `{"string": 1, "fret": 3}`.
- The tuning is saved as `stringConfigs` in the first measure of the part, with the sounding pitch of each string.
- The transposition is saved as the `transposition` of the MNX part.
- The notation of each staff is saved as vendor data on the part, because MNX cannot say it: `"_x": {"keyscore": {"staffNotations": ["both"]}}`.
  It is left out when every staff of the part is `standard`.
- Techniques will be saved as vendor data too, because MNX has none of them yet.
- `stringConfigs` and `tab` came into MNX in late 2026.
  Move the MNX commit in `cmake/Resources.cmake` to one that has them.

## Techniques

These are what band scores use, grouped by how they attach to the notes.
None of them is in step 14.

| Group | Techniques | Shape |
| --- | --- | --- |
| Between two notes | hammer-on, pull-off, slide (legato and shift), tapping | An arc or a line from one note to the next, like a slur. |
| Into and out of a note | slide in, slide out | A line before or after one note. |
| On a note | dead note (x), ghost note (parentheses), natural harmonic, pinch harmonic, tapped harmonic, picking direction, accent | A mark or a changed fret. |
| Bends | bend, release, pre-bend, bend and release, with the amount: 1/4, 1/2, full and more | A curved arrow over the tab staff, with its amount. |
| Over a range | palm mute (P.M.), let ring, pick scratch, vibrato, whammy bar, tremolo picking, trill | A text with a line, or a wavy line, over a range of time. |
| Free text | any technique without a symbol, such as a squeal | A text over the tab staff at a time, with a line over a range if needed. |
| Chords | chord names, chord diagrams | Over the standard staff. |
| Rhythm | rhythm slashes | Slashes instead of noteheads. |

The order after step 14:

1. Between two notes: hammer-on, pull-off and slides.
   They reuse the model and the layout of slurs.
2. On a note: dead notes, ghost notes and harmonics.
3. Bends and vibrato.
4. Over a range: palm mute, let ring and pick scratch, and free text for techniques without a symbol.
   They share the drawing of a text with a line.
5. Chord names and diagrams.
6. The rest.
