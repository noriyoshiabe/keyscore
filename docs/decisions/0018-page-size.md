# 0018. Take the page size from the window

Status: accepted.
Superseded by 0043.
Date: 2026-11-08.

## Context

Lines are stacked on pages, and the pages need a size.
A printed score uses a paper size, such as A4, and a staff size in millimeters.
The app has no scrolling, no zoom and no printing yet, so it can only show what fits in the window.

## Decision

- The page is the size of the window, in staff spaces.
- A page has the same margin on all sides.
  Lines fill the width between the margins.
- A system that does not fit below the last one goes to a new page.
  A system that is taller than the page still gets a page of its own.
- The pages stand one under the other, with a gap between them.
  Only the first page is seen until the window can scroll.
- A paper size and a staff size come with printing.
  They only change the page size given to `LayoutInflater::inflate`.

## Alternatives

- Use A4 at a fixed staff size now.
  Without scrolling, most of a page would be cut off in a small window, and the tests would need large images.
- Use one page that is as long as the score.
  There would be no page breaks to test, and printing would need them later anyway.

## Consequences

- The line breaks change with the window size, once a resize reaches the layout (roadmap step 7).
- The layout code does not know whether a page is a window or paper.
- Pages after the first cannot be seen yet.
