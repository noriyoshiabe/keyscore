# 0044. Scroll the window in the core

Status: accepted.
Date: 2026-12-02.

## Context

Roadmap step 12 makes the window scroll through all pages, which `0043` puts on A4 paper.
The canvas of the app is a `QQuickPaintedItem`, and `Window` in the core draws the views and finds the view under the mouse.
The cursor of the editor will need to bring itself into sight, and the core decides where it is.

## Decision

- `Window` keeps how far it is scrolled down, from the top of the first page, in staff spaces.
  `scrollTo` keeps it between the top of the first page and the bottom of the last.
- The canvas stays the size of the window.
  `Window::draw` and the mouse events move by the scroll position.
- Only the pages in sight are drawn.
- The pages are shown as paper: white sheets with a shadow, on a gray ground, with the gap between pages around them too.
  `Window::showsPaper` turns this off.
  The tests turn it off, so the snapshots show the pages alone, as they would be printed.
- The scroll position is not saved in the document.

## Alternatives

- A `Flickable` or `ScrollView` in QML around a canvas as large as all pages.
  A `QQuickPaintedItem` paints into a texture of its own size, so a long score would need a huge texture.
  The core would also not know what is in sight, which the cursor needs.
- Draw the paper in the snapshots too.
  Every snapshot would change, and would show what is only on the screen.

## Consequences

- The app only passes the scroll bar and the wheel to `Window`.
- A long score draws as fast as a short one, but is still laid out in full after each change.
- A horizontal scroll needs more work, if a zoom comes later.
