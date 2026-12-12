# 0064. Warnings for what is skipped when a file is read, and the places of errors

Status: accepted.
Date: 2026-12-12.

## Context

`0003` says that notation Keyscore does not support is not a failure: the file loads, and a warning is collected.
No warning was collected yet.
`DocumentParser` skipped grace notes, tremolos, the notes of a drum kit, extra voices and some ties and slurs without a word.
A barline type, a clef sign or a staff notation that it did not know failed the whole file.
An error did not say where in the file it was.

`0063` lets a file with content that Keyscore does not know open, so what is skipped grows, and the user needs to know it.

## Decision

- `Document::fromFile` returns a `ParsedDocument`: the document and the `ParseWarning`s of what was skipped or read as something close.
  It is the one way to read a file, for the app and the tests.
- A `ParseWarning` is a kind, from an enum, and the numbers of the part and the measure, from 1, with 0 where it is not in one.
  The text of each kind is written in one place, `parseWarningMessage`.
  So the text can later be translated, whichever layer does it.
- These are warnings, and the file opens:
  content of an unknown type, grace notes, tremolos, spaces, the notes of a drum kit, the voices of a staff beyond the fourth, ties and slurs that Keyscore cannot store, transpositions that are not by octaves, and tunings after the start.
- These are read as something close, with a warning:
  a barline of an unknown type becomes a regular one, a staff notation that is not known becomes standard, and a clef of an unknown sign is skipped.
- A value that Keyscore cannot read at all stays an error: an unknown note value or step, a denominator of zero, a staff that the part does not have, or a value out of range.
  The error starts with its part and measure, such as `In part 1, measure 2:`.
- A file that Keyscore saves reads back without warnings, which the round-trip tests check.

## Alternatives

- Keep `Document::fromFile` returning only the document, and add another function for the warnings.
  The app and the tests would read files in two ways.
- Write the warnings as text in `DocumentParser`.
  Grouping them by kind for a summary, and translating them, would need the text to be parsed back.
- Make unknown values of every kind warnings.
  A note without a known value or step has no time or pitch to keep, so the file cannot be read as it means.

## Consequences

- The app can show what a file lost, which `DocumentManager` does next.
- A new kind of skipped notation needs a new value of `ParseWarningKind` and its text.
- The content of a tuplet that is not an event is still dropped by `MNX` without a warning.
  The refactoring of reading MNX in `docs/roadmap.md` moves that decision to `DocumentParser`.
