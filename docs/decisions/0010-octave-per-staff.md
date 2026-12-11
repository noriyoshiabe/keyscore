# 0010. Choose the octave from an octave per staff

Status: accepted.
Moving the chord just entered with the octave is superseded by 0028.
The rule for an open chord was in 0023.
A note name with `Shift` is no longer a sharp, by 0059.
Date: 2026-11-03.

## Context

`0007` chooses the octave of a new note as the one nearest to the note before it.
This saves keys for melodies, but the result depends on the notes before.
In a chord, where several keys are pressed together, it is hard to tell which octave each note gets.
In drum parts, each note name stands for an instrument, so it must always land on the same staff position.

## Decision

- Each staff has an octave in the editor state.
  A note name enters the note between C and B of that octave.
- The default depends on the clef: C4 for G clef, C clef and percussion, C3 for F clef.
- `Shift` + `Up` or `Down` moves the octave by one, and it stays there.
  If the chord before the cursor was just entered, it moves with the octave.
- `Up` and `Down` move the selected notes, or the chord before the cursor, by a semitone.
  The new spelling is the first of these that fits:
  one that needs no accidental where the note is, the natural, a sharp going up or a flat going down.
  So F sharp in G major goes down to F natural, and A in B flat major goes up to B flat.
- The octave is not saved with the document.
- This replaces the octave rule of `0007`.

## Alternatives

- Keep the nearest octave of `0007`.
  It is shorter for stepwise melodies, but chords and drum parts become hard to predict.
- `Ctrl` + `Up` and `Down` for the octave.
  The note names `A` to `G` are all under the left hand, so chords are held with the left hand.
  The right hand must then press the modifier and the arrow together.
  The right `Shift` sits next to the arrows on most keyboards, but the right `Ctrl` is far, and some laptops have none.
- `<` and `>` to move the octave, and another key to fix one note.
  Two ways to change the octave were confusing, and fixing one note and keeping the octave would conflict.
  With one key for both, every fix also means "from here on, this octave".
- `'` and `,` after a note, as in LilyPond.
  They do the same as `Shift` + `Up` and `Down`, and `'` needs `Shift` on a JIS keyboard.
- `Up` and `Down` by a scale step instead of a semitone.
  A wrong note name is easy to type again, but a wrong accidental is not.
  A semitone also gives a natural against the key signature: F sharp in G major, then `Down`.
  Most notation editors use a semitone for these keys.

## Consequences

- The same keys always give the same pitches on a staff.
- A melody that crosses from B to C needs one extra key.
- `ContextResolver` no longer chooses the octave.
  It still gives the clef, which sets the default octave.
- A key to change the spelling, such as C sharp to D flat, is still needed.
- `Shift` also makes a sharp with a note name.
  A note name pressed while `Shift` is still down gets a sharp.
