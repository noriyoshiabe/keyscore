# 0045. Keep the cursor in sight

Status: accepted.
Date: 2026-12-02.

## Context

The window scrolls through all pages, as `0044` describes.
Keyscore is keyboard first, so the cursor must not get lost out of the window while notes are typed, and all pages must be reachable without a mouse.

## Decision

- After every key, `Window::revealCursor` scrolls as little as it takes to show the system of the cursor.
  A system owns the page up to the middle of the gaps to the systems next to it, but no further than the page margin and the room for stems.
  So every staff of the system shows with its stems, and the first system of a page shows the top of the page.
  When that is higher than the window, it shows the cursor with the room for stems around it.
- A click, the wheel and the scroll bar do not move the window to the cursor.
  The user may look at another page and click there.
- `Page Up` and `Page Down` move the cursor, not only the window.
  The cursor goes to the start of the measure that is one window higher or lower on the screen: the measure of the nearest system that is nearest across.
  The window scrolls by as much as the cursor moved, so the cursor keeps its place on the screen as far as the pages allow.
- `Ctrl` + `Home` and `End` move the cursor to the start and the end of the piece.

## Alternatives

- `Page Up` and `Page Down` scroll the window and leave the cursor.
  The next note would make the window jump back to the cursor, so the keys would only be good for looking.
- Move by a page of paper instead of a window.
  A page of A4 is often higher than the window, so systems in between would be skipped.
- Keep the cursor in the middle of the window, or scroll by whole windows.
  The view would jump on every line, where a small scroll keeps the eye on the music.

## Consequences

- The cursor is always in sight while typing, at any window size.
- The keys need the layout, so `Controller` asks `Window` for the measure, and the moves do not belong to `Editor` alone.
- A system higher than the window, as in a large band score, shows only a part of itself around the cursor.
