# 0039. Ask before closing a window with changes

Status: accepted.
Partly superseded by 0040: what a quit does after the first window asks.
Date: 2026-12-02.

## Context

Roadmap step 11 asks before closing a window with unsaved changes.
`Editor::isModified` tells whether there are changes (`0038`).
A window closes by `Ctrl` + `W`, by its close button, and when the app quits.

## Decision

- `DocumentWindow.qml` refuses the close of a modified window, and asks whether to save, not to save, or to cancel.
- Save writes to the file of the document, and closes when the save succeeds.
  An untitled document asks for a file first, and stays open when that dialog is canceled.
- Not saving closes the window, and cancel keeps it open.
- `DocumentManager` deletes a window when it is hidden, not when it is asked to close.

## Alternatives

- Ask with a dialog from C++.
  The dialogs of `QtQuick.Dialogs` are in QML, and the file dialog to save an untitled document is already there.
- Keep the changes of a closed window, and bring them back when the file opens again.
  It needs a place to keep them, and is more than this step needs.

## Consequences

- A quit closes the windows, so it asks about each window with changes, and a window that refuses stops the quit.
  How this feels with several such windows has to be checked by hand on each system.
- The app tests check the questions through the functions of `DocumentWindow.qml`, because the dialogs of the offscreen platform cannot be answered from a test.
