# 0026. Give every staff four fixed voices

Status: accepted.
Date: 2026-11-08.

## Context

`V` moves the cursor between the voices of a staff.
Until now a staff had as many voices as `DocumentParser` or a test added.
A voice that the cursor reaches may have no notes yet.
Creating voices on demand raised questions without good answers:
whether a voice 3 can exist without a voice 2, what happens to the numbers when a voice becomes empty, and how undo keeps track of them.

## Decision

- Every staff has four voices, numbered 1 to 4.
  `Document::addStaff` creates them, and there is no way to add or remove one.
- An empty voice draws nothing.
  The layout fills only voice 1 with rests in every measure, and the others only where they have events.
- The number of a voice never changes.
- The stem direction will come from the number: up for voices 1 and 3, and down for 2 and 4, where more than one voice has notes.
  It is not built yet.
- `DocumentParser` puts the sequences of a measure into voices 1 to 4 in order, and skips the others.

## Alternatives

- Create a voice when its first note is entered, and pack the voices, so that the index is the number.
  When a voice in the middle becomes empty, the later voices would move up and change their numbers.
- Create voices only with an explicit command, and give each voice a stem direction of its own, as Dorico does.
  It needs commands to add, remove and reorder voices, and to change their direction.
- Keep a number in each voice, so that voice 3 can exist without voice 2.
  The number and the index differ, and every place that uses the index must use the number instead.

MuseScore and Sibelius also have four voices per staff.
Notation rarely needs more than two voices on a staff, and four leaves room.

## Consequences

- The cursor can always point to any of the four voices.
- No command creates or removes voices, so undo does not have to.
- MNX with more than four sequences in a measure of one staff loses the others.
- Writing MNX must skip empty voices.
