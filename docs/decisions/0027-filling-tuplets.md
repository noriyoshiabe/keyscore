# 0027. Enter only what fits into a tuplet, and keep its length when a note is deleted

Status: accepted.
Partly superseded by 0036: rests are entered and deleted as empty time.
Date: 2026-11-08.

## Context

`0011` stores tuplets as groups in the voice, and lets the notes with the same ratio fill a group.
It does not say what happens when a note does not fit: a note of another ratio, a note without a ratio, or a note longer than the empty part.
It also does not say what deleting one note of a group does to the events after it.

## Decision

- Inside a group, a chord is entered only when it has the ratio of the group and fits into the empty part at the cursor, up to the next event or the end of the group.
  Otherwise nothing is entered.
- Deleting a note in a group leaves its place empty, and the later events do not move.
  The layout draws rests there.
- Deleting the last note of a group deletes the group, and the later events move forward by its length.
- A rest is entered and deleted in the same way as a chord.

## Alternatives

- Insert a note that does not fit, and move the later events back by what is missing.
  The group would then end inside the moved events, or grow, and its ratio would no longer hold.
- Turn a note without a ratio inside a group into a nested group, or end the group at the cursor.
  Nested groups are planned for later, and ending a group early changes notes that are already there.
- Move the later events forward by the length of a note deleted in a group.
  The group keeps its length, so the events after it would end up inside it.

## Consequences

- A group always keeps its length, from the first note until it is deleted with its last.
- A key that is refused does nothing, and the status bar shows no reason yet.
- Nested groups can later take over the case of another ratio inside a group.
