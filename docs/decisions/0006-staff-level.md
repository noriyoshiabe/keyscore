# 0006. Put clefs and voices under a `Staff`

Status: accepted.
Date: 2026-10-29.

## Context

A `Part` held its clefs and voices directly.
A piano or an organ part has two or three staves, and each staff has its own clef.
`LayoutPlan` and the cursor already talk about a part, a staff and a voice, but the model had no staff.

## Decision

- Add `Staff` between `Part` and `Voice`.
  A `Staff` holds its clefs and its voices.
- A `Voice` belongs to one staff and points to it with `parent`.
- `Document::addStaff` adds a staff.
  `addVoice` and `setClef` take a staff instead of a part.
- Every part has one staff until the parser reads the staff numbers from MNX.

## Alternatives

- Keep voices under the part and give each event a staff number, as MNX does.
  Cross-staff notes would be easy.
  But every reader would have to filter events by staff, and the clef in effect would depend on each event.
- Keep one staff per part and add staves later.
  Every reader of `Part` would change again then.
  Adding the level now, while each part has one staff, keeps the change small.

## Consequences

- The clef in effect for a voice is the clef of its staff.
- The layout and the cursor address a voice by part, staff and voice.
- Notes that cross to another staff need an override on the event later.
