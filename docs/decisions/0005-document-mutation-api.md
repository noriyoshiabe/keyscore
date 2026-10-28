# 0005. Change documents only through `Document` methods

Status: accepted.
Date: 2026-10-28.

## Context

`DocumentParser` and `NoteCommand` changed the model structs directly.
Each of them set parent pointers in its own way, and the parser forgot `Note::parent`.
Observers got no information about what changed, so they could only rebuild everything.
A layout cache needs to know which range of the piece changed.

## Decision

- All changes to a document go through methods of `Document`:
  `setTimeSignature`, `setBarline`, `addPart`, `addVoice`, `setClef`, `insertEvent`, `removeEvent` and `shiftEvents`.
- The methods set parent pointers and record a `ChangeSet`.
- A `ChangeSet` is one range of time `[begin, end)`.
  No `end` means the end of the piece.
  Several changes merge into the smallest range that covers them all.
- The ranges are:
  - An event: from its time to its end.
  - A context change, such as a clef, a time signature or a barline: up to the next change of the same kind.
  - `shiftEvents`: from the earlier of the old and the new time to the end of the piece.
  - A new part or voice: the whole piece.
- The methods only record.
  `Document::notify` sends the merged `ChangeSet` and clears it.
  A command calls `notify` once after all of its changes.
- `DocumentParser` and `Document::newDocument` call `notify` when they finish, with no observers, to drop the changes made while building.
- The model structs keep public members.
  The rule is a convention, also written in `docs/coding-rules.md`.

## Alternatives

- Make the members of `Document` private and add read accessors.
  The structs below `Document`, such as `Part` and `Voice`, are still reachable through `std::shared_ptr` and stay writable.
  So it would only protect the top level, and it would need new member names.
  This can be revisited when readers get `std::shared_ptr<const T>`.
- Notify after each method call.
  A command such as an insert makes two changes, so observers would rebuild twice and see a half-done state in between.
- A list of ranges instead of one range.
  Edits in one command are close together, so one range loses little.
  It can be changed later without changing the methods.

## Consequences

- Parent pointers are set in one place.
  Loaded notes now have their parent and draw their stems.
- Insert mode is implemented with `shiftEvents`.
- Observers can rebuild only the measures in the `ChangeSet` once layouts are cached.
- Nothing stops code from writing to the structs directly.
  Reviews must check it.
- A new kind of change needs a new `Document` method and a rule for its range.
