# 0013. Record snapshots as SVG text

Status: accepted.
The exact comparison of the numbers is superseded by 0069.
Date: 2026-11-03.

## Context

The snapshot tests compared PNG images with a tolerance.
This had two problems:

- Git cannot store PNGs as small deltas, so every update adds the full size of each changed image to the history.
  A change that shifted the whole score added 49 KB for 7 images, and images will grow in number and size.
- The tolerance hid real changes.
  A notehead moved by half a pixel changed at most 284 pixels, and the limit was 320.

Steps 4 to 6 of the roadmap rely on snapshots to show that the output did not change.

## Decision

- Snapshots are SVG files in `tests/snapshots/`, compared exactly as text.
- `SvgContext` is a test-only `DrawContext` that writes them.
  It writes the final shapes in absolute pixels, one per line, rounded to fixed decimals.
  Glyph outlines appear once in `<defs>`, and each use refers to them.
  It keeps the drawing order, because the order decides what overlaps what.
- Each snapshot test also writes a PNG from `PainterContext` to `snapshot-output/` in the build directory, to check by eye.
  These PNGs are not committed.
- `PainterContextTest` checks `PainterContext` by reading pixels of simple shapes.
  It needs no image files.

## Alternatives

- Keep PNG.
  It tests the real renderer, but has the two problems above.
- Use `QSvgGenerator` with `PainterContext`.
  It needs less code, but it adds a dependency on Qt SVG, and its output depends on the Qt version.
- Record the `DrawContext` calls.
  Then a change of `save()` and `translate()` nesting fails a test although the output is the same, which defeats the purpose for refactoring steps.
- Keep a few PNGs as the baseline for `PainterContext`.
  They would change with the layout, and the same bugs can be found by checking pixels in code.
- Render SVG in the tests with a tool such as `rsvg-convert`.
  It adds an external dependency for no gain in what the tests detect.

## Consequences

- The same score shift adds 3 KB to the history instead of 49 KB.
- A failure shows the first different line, so it is clear which shape changed and by how much.
- The result should not depend on how a platform rasterizes.
  This has only been run on macOS so far.
  If glyph outlines or rounding differ on Windows or Linux, the comparison needs a small numeric tolerance.
- A changed drawing order fails a test even if nothing overlaps.
- The committed SVG and the PNG to check by eye come from two renderers, so a bug in `SvgContext` does not show in the PNG.
  After a change to `SvgContext`, open some SVGs in a browser and compare them with the PNGs.
  ImageMagick's internal SVG renderer is not suitable for this, because it ignores stroke colors and widths on these files.
