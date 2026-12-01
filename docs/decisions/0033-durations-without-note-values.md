# 0033. Store how long an event sounds, not how it is written

Status: accepted.
Date: 2026-12-01.

## Context

A `VoiceEvent` had a `NoteValue` as its duration: a length, a base value and dots.
`RhythmSpelling` wrote an event that fits in its measure with this value, and split the others.
Roadmap step 10b makes notes that are tied in every note one event, as Dorico does.
Such an event can be as long as a quarter and a 16th, which no single note value is.
Keyscore also has no way to force how a duration is written, so the written value of an event has no use of its own.

## Decision

- `VoiceEvent::duration` is a `Fraction`: how long the event sounds.
  In a tuplet it is the real duration, such as 1/12 for an eighth of a triplet.
- `RhythmSpelling` decides the note values of every event from its time and duration, and from the ratio of its tuplet.
- A typed note value only gives the length of the event that it enters.

## Alternatives

- Keep the `NoteValue`, and ignore its base and dots.
  Every event would carry values that may not match its length.
- Keep the `NoteValue`, and let a typed value stay as typed where it fits.
  This is the force duration of Dorico.
  Keyscore keeps to common notation, where the rules decide, so it is left out until it is needed.

## Consequences

- The written form of every note follows the rules, and changes with them.
- A note value typed with more dots than `RhythmSpelling` writes becomes tied notes.
