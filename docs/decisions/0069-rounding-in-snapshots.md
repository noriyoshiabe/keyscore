# 0069. Allow for rounding in the snapshots

Status: proposed.
Date: 2026-12-27.

## Context

The snapshots are compared exactly as text (`0013`).
They were recorded on macOS.
The first run on Linux, with GCC 14 on x86-64, matched all of them but one.
In `line-breaks.svg`, the x of eight shapes was 0.01 pixels less, such as 245.26 for 245.27.
`0013` expected this, and named a small numeric tolerance as the answer.

## Decision

- Two numbers match when they have the same number of decimals and differ by at most one in the last of them.
  This is 0.01 pixels for positions, and 0.0001 staff spaces for glyph outlines.
- Everything else is still compared exactly: the shapes, their order, the colors, the glyph names, and the numbers without decimals.
- `KEYSCORE_UPDATE_SNAPSHOTS=1` does not write a snapshot that matches.

## Alternatives

- Write fewer decimals.
  A value close to the middle of two steps still rounds either way.
- Keep a snapshot for each platform.
  Every change of the output would then need an update on each of them.
- Use a tolerance in pixels, such as 0.05.
  It would hide more than the difference that was seen.

## Consequences

- The same snapshots pass on macOS and Linux, and an update on one does not rewrite them for the other.
- A move of 0.01 pixels goes unnoticed.
  The moves do not add up, because each run is compared with the committed snapshot.
  The half pixel that the tolerance of the PNGs hid (`0013`) is still found.
