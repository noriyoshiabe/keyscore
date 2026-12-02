# 0038. Keys for files in the core, and one window for each document

Status: accepted.
Partly superseded by 0041: links and permissions on save.
Date: 2026-12-02.

## Context

Roadmap step 11 adds commands to make a new document, open a file and save.
They need the file dialogs and the windows, which only the Qt app has.
The keys of the editor are in `Controller::keyMap` in the core, matched by key code (`0012`).
`Ctrl` + `W` was a `Shortcut` in `DocumentWindow.qml`.
Keys may become configurable later, which needs all of them in one table.

The window also needs to know whether the document has changes that are not saved.

## Decision

- Every key is in `Controller::keyMap`, the keys of files and windows too.
  `Ctrl` + `N` makes a new document, `Ctrl` + `O` opens a file, `Ctrl` + `S` saves, `Ctrl` + `Shift` + `S` saves as, and `Ctrl` + `W` closes the window.
- The controller sends these actions along the responder chain to `Controller::appResponder`, which the app sets.
  In the app, `CanvasResponder` turns them into signals of `MainCanvas`, and `DocumentWindow.qml` shows the dialogs.
- Each document has its own window.
  `Ctrl` + `O` opens the file in a new window.
  When the window of `Ctrl` + `O` is untitled and has no changes, such as the one that opens with the app, the new window takes its place.
  A file that is already open is not opened again, and its window comes forward.
- A document is modified when the top of the undo stack is not the command that was on top at the last save.
  So undo back to the save makes the document unmodified again.
- A save finishes the open chord first, so the file has what the window shows.
- A file is saved as `.json`, as the MNX examples are.
- A save writes a file next to the target and renames it over the target.

## Alternatives

- Keep the keys of files as `Shortcut`s in QML.
  The core would not need to know the app, but the keys would be in two places, and a configurable table would have to cover both.
- Count changes since the save.
  Undo back to the save would still mark the document as modified.
- Open a file in the window of `Ctrl` + `O`, in place of its document.
  The window would need to ask about the changes of the old document first, and a user who wants both open would have no way to do it.
- Write the file in place.
  A failed save could leave neither the old file nor the new one.

## Consequences

- The core tests check that the keys reach the app, and the app tests in `tests/AppTest.cpp` check the windows on the offscreen platform.
- `Alt` + `F4` on Windows closes the window through the system, not through `keyMap`.
- A menu bar, when it comes, can take its items and keys from the same actions.
- The rename makes a new file, so a link at the path is replaced by a file.
