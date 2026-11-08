# 0021. Show the input state in a QML status bar, with the text from the core

Status: accepted.
Date: 2026-11-08.

## Context

`docs/input.md` asks for a status area.
It shows the note value, the keys of a note value being typed, an error, the octave, and whether hold and slur are on.
The core does not depend on Qt, and it draws only through `DrawContext`, which has no text drawing yet.

## Decision

- `Controller::statusText` writes the status as one string.
- `MainCanvas` gives it to QML as the `status` property, and `DocumentWindow.qml` shows it in a bar under the score.
- `Controller` notifies its observers after each input, and `MainCanvas` then signals that the status changed.

## Alternatives

- Draw the status in the core, under the page, with `DrawContext`.
  The SVG snapshots would show it.
  But the core would need text drawing with a text font, which only the status needs.
  The status also does not belong to the page, which the window shows as the score.
- Give QML each part of the status as its own property.
  It allows richer display later, but needs a property and a signal for each part now.
  One string is enough until the display needs more.

## Consequences

- Tests check the status through `statusText`, without a display.
- The snapshots do not show the status.
- The canvas, and so the page, is shorter than the window by the height of the bar.
