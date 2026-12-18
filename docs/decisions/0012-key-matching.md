# 0012. Match keys by key code and treat Command as Ctrl on macOS

Status: accepted.
Superseded in part by 0068: the note keys are matched by their place on the keyboard.
Date: 2026-11-03.

## Context

Keyscore runs on macOS, Windows and Linux (see `README.md`).
Keys with modifiers produce different text on each system and keyboard layout.
For example, `Alt` + `C` on macOS types "ç", and `<` is `Shift` + `,` on US and JIS keyboards but its own key on German ones.
The undo keys used `Super`, which is the Windows key on Windows and Linux.

## Decision

- Keys are matched by the Qt key code and the modifiers, not by the text they produce.
  So `Alt` + `C` is C with `Alt` on every system.
- In the core, `Ctrl` means the Command key on macOS and the Control key elsewhere.
  Qt already maps them this way.
- `Alt` means the Option key on macOS.
- Auto repeat events are ignored for note keys.
- Every key binding is checked on all three systems before a release.

## Alternatives

- Match by the produced text.
  It follows the layout, but modifiers change the text, so note names with `Alt` cannot be found.
- Match by scan code, the position of the key.
  It is stable for modifiers, but on a French keyboard the key labeled A would not enter A.

## Consequences

- The note names follow the labels on the keyboard.
- `Ctrl` + `Alt` is AltGr on many European layouts on Windows.
  The double flat keys may need to change after testing there.
- Undo and redo become `Ctrl` + `Z` and `Ctrl` + `Shift` + `Z`, which fixes the bug in the roadmap.
