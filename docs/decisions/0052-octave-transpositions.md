# 0052. Keep written pitches in the model, and read only octave transpositions

Status: accepted.
Date: 2026-12-08.

## Context

MNX writes the sounding pitch of a note.
The `transposition` of an MNX part gives the interval from the sounding pitch to the written one.
The strings of a string config are in sounding pitch too.
The model keeps the written pitch of notes and strings (`0048`).
So reading and saving have to convert between them.

A guitar and a bass need a transposition of an octave.
Other transposing instruments, such as a clarinet in B flat, are written in another key than the piece.
Keyscore has one key for the whole piece, so it cannot write a part in another key.
The MNX examples `keyfifths-flip.json` and `keyfifths-flip-2.json` have such transpositions.

## Decision

- A transposition by octaves is kept on the part, as the number of octaves that it sounds above its written pitch.
  An interval is by octaves when its `halfSteps` is a multiple of 12, and its `staffDistance` is 7 for every 12 half steps.
- Reading converts the pitches of the notes and the strings of such a part to written pitch.
  Saving converts them back, and writes the transposition.
- Other transpositions are skipped.
  The pitches of the part are read as written, as before there were transpositions.
- `written` on MNX notes, the spelling in a transposed part, is not read.

## Alternatives

- Keep sounding pitches in the model.
  The staff, the spelling, the key and the input all work in written pitch, so every one of them would convert.
- Read every interval, and convert the pitches.
  The key is not transposed, so the part would be drawn with accidentals on many notes.
- Keep other intervals on the part without converting the pitches.
  The pitches would then be sounding pitches that the model calls written, and a save would write them transposed again.
- Refuse a file with another transposition.
  Notation that Keyscore does not support is skipped, not refused (`0003`).

## Consequences

- A guitar or a bass saves and reads back as the same document.
- A part with another transposition is drawn in sounding pitch, and a save loses its transposition.
  Its pitches stay right as sounding pitches.
- Transposing instruments in other keys need the key of each part, from the key of the piece and its transposition.
  They are in the later work of `docs/roadmap.md`, and will replace this record.
