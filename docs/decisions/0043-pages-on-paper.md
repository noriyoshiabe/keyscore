# 0043. Lay out pages on paper

Status: accepted.
Supersedes 0018.
Superseded in part by 0076: a staff is 6 mm high.
Date: 2026-12-02.

## Context

`0018` took the page size from the window, because the window could not scroll.
Roadmap step 12 makes the window scroll through all pages.
With scrolling, a page as high as the window breaks pages at an arbitrary place, and a resize breaks every line again.
A score that is entered is meant to be printed later, on paper.

## Decision

- A page is A4 paper, 210 by 297 mm.
- A staff space is 1.75 mm, so a staff is 7 mm high.
  The margins are 15 mm on all sides.
- `PageFormat` holds the size and the margin in staff spaces, and `LayoutInflater::inflate` takes it.
  The page format is fixed for now, and is not saved in the document.
- The pages fill the width of the window.
  A resize changes only the number of pixels per staff space, and does not lay out the score again.
- The tests give a page format of their own.
  The snapshots use a page as large as their image, at 10 pixels per staff space, with margins of 2 staff spaces, as before.

## Alternatives

- Keep the page at the size of the window, as `0018` did, and scroll.
  Page breaks would come at the height of the window, and the lines would move with every resize.
- One page as wide as the window and as long as the score.
  `0018` turned it down: there would be no page breaks to test, and printing needs them.
- A zoom chosen by the user instead of fitting the width.
  It needs keys and a horizontal scroll.
  It can come later, and fitting the width stays the default.

## Consequences

- The line and page breaks do not depend on the window.
  They are the ones that a print will have.
- In a small window the notes are small.
  A zoom will help.
- The paper and the staff size need a setting, and likely a place in the saved file, later.
- The layout code still does not know whether a page is on the screen or on paper.
