# 0040. Go on with a quit after each window with changes answers

Status: accepted.
Date: 2026-12-02.

## Context

A quit closes the windows in turn, and Qt stops it at the first window that refuses to close (`0039`).
That window asks about its changes, but after the answer the quit did not go on.
The other windows with changes were left open without a question, and the app kept running.
On macOS, an app asks about each document in turn and then quits, unless one of the questions is canceled.

## Decision

- `DocumentManager` watches the `QEvent::Quit` of the app, and keeps that a quit is going on.
- When a window that asked about its changes closes during a quit, `DocumentManager` sends the quit again.
  The next window with changes then asks, and the app quits after the last one.
- Cancel in the question, cancel in the save dialog of an untitled document, and a failed save stop the quit.
  The window calls `DocumentManager::cancelQuit`.

## Alternatives

- Ask about all the windows with changes in one dialog, as some apps on Windows do.
  It needs a dialog of its own, and the save dialogs of untitled documents would still come one by one.
- Leave the quit to stop at the first window.
  The user has to quit again for every window with changes.

## Consequences

- A quit asks about the windows with changes one at a time, in the order in which Qt closes the windows.
- The app tests send `QEvent::Quit` to check the order, because a test has no event loop to quit.
