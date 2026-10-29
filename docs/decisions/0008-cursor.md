# 0008. Address input with a `Cursor` of indices

Status: accepted.
Date: 2026-10-29.

## Context

`NoteCommand` wrote to the first voice of the first part, at `Editor::caretTime`.
Input must go to any part, staff and voice.

## Decision

- `Editor::cursor` is a `Cursor`: part, staff and voice as indices, and a time.
- `Editor::cursorStaff` and `cursorVoice` look up the staff and the voice.
  A cursor that points to nothing is a bug and throws.
- A command copies the cursor when it is created, and restores it on undo.
- `NoteCommand` asks `ContextResolver` for the octave and the alter of the new note.
  So in G major, `F` enters F sharp.

## Alternatives

- Hold `std::shared_ptr`s to the part, staff and voice.
  The cursor would follow a staff when another staff is inserted before it.
  But it would keep a removed voice alive, and copying and comparing it would be less simple.
  The cursor is a value type now, and can switch to pointers if moving staves needs it.
- Keep entering at octave 4 and with no alter.
  Every note above or below that octave would need an extra key.

## Consequences

- Undo restores the cursor exactly.
- When parts, staves or voices are added or removed, the commands that do it must fix the cursor indices.
- No key moves the cursor between parts, staves or voices yet.
  The input design review decides the keys.
