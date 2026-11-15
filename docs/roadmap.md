# Roadmap

This is the planned order of work.
Each step keeps all tests passing.
Snapshots should not change unless the step is meant to change the output.

When a step is done, add `(done)` to its heading and keep the step.
Update `docs/design.md` in the same commit.
Do not renumber the steps.
Other notes refer to them by number.
When every step is done, rewrite this file for the next phase.
Git history keeps the old one.

## 1. Document mutation API (done)

- All changes to a `Document` go through its methods, for example `insertEvent` and `shiftEvents(from, duration)`.
- These methods set parent pointers and keep indexes up to date.
- `DocumentParser` and every `Command` use the same methods.
- `Document::notify` carries a `ChangeSet`.
  A `ChangeSet` is a range of time, not a range of measure numbers.
  A change to context, such as a clef, covers the range up to the next change of the same kind.

## 2. Staff, context and cursor (done)

- Add a `Staff` level under `Part`, even while every part has one staff.
- Add `ContextResolver`.
  It answers which clef, key, time signature and accidentals are in effect at a time on a staff.
  Layout uses it for staff positions.
  Input uses it to choose the octave.
- Add `Cursor` (part, staff, voice, time) to `Editor`.
  Commands act on the cursor instead of `parts[0]->voices[0]`.

## 3. Virtual methods instead of visitors (done)

- Each element layout derives from `ElementLayout` and implements `alignmentKey`, `margin`, `measure` and `draw`.
- `LayoutAligner` and `LayoutDimensioner` become plain loops over these methods.
- One generic `View` draws any `ElementLayout`.
  Views keep hit testing and repaint areas.
- Selection uses element IDs.
- See `docs/decisions/0002-virtual-methods-instead-of-visitor.md`.

## 4. Measure split in `LayoutPlan` (done)

- `LayoutPlan` splits notes that cross a barline and adds ties.
  Every piece keeps the ID of the original event.
- `LayoutPlan` fills gaps with rests.
- Start with a split at the barline only.
  Splits by beat come later.

## 5. Lines and pages (done)

- A measure layout depends only on the measure content and the context at its start.
  It does not read other measures.
- Add `SystemHeaderLayout` for the clef and key at the start of each line.
- Add `LineBreaker`.
  Input is a list of measure widths and the page width.
  Start with a greedy fill.
  A breaker that never breaks gives a horizontal view.
- Stretch the springs of each line to the page width.
- Stack lines on pages.
- Draw elements that cross measures, such as ties, slurs and beams, after the line is placed.
- Views become `PageView`, `SystemView` and `MeasureView`.
  They place what the layout has decided.

## 6. Cache measure layouts (done)

- Cache measure layouts by a hash of the measure content (times relative to the measure start) and its context.
- After a change, rebuild only the measures whose content or context has changed, then break lines again.
  The layout finds them by their keys, and does not read the `ChangeSet`.
  See `docs/decisions/0019-measure-layout-cache.md`.
- Draw a key change inside a line, after the barline.
  A measure with a key change that starts a line leaves its key signature to the system header, so it needs a second width without it.
  Add the courtesy key signature at the end of the line before, and the naturals that cancel the old key.
  See `docs/decisions/0016-system-header.md`.

## 7. Bug fixes (done)

Many known bugs are in code that the steps above rewrite.
Fix the rest after that.
Check a bug off when it is fixed.

- [x] Examples skipped in `tests/MNXExamplesTest.cpp`.
- [x] Notes shorter than an eighth and longer than a whole note have no notehead, and throw in the layout.
- [x] `DocumentParser` ignores dots: a local `dots` shadows the outer one in `parseEvent`.
- [x] `DocumentParser` does not set `Note::parent`, so loaded notes have no stems.
- [x] `DocumentParser` creates a new `Voice` for every measure.
- [x] Rests crash the layout: `std::ranges::max` on an empty range in `Layout.cpp`.
- [x] A ledger line is drawn for every C, whatever the octave and clef.
- [x] Every clef is drawn on the line of the treble clef.
- [x] The undo keys use `Super` on Windows and Linux.
  `0012` makes them `Ctrl`, which is Command on macOS.
- [x] A window resize does not reach the layout.
- [x] `PainterContext` initializes the pen differently from `DrawContext` defaults.
  Add the default pen to `tests/PainterContextTest.cpp`, and change the default width in `tests/SvgContext.h` to match.
- [x] Exceptions reach the Qt event loop.
  A file that does not open closes every window.
- [x] Only the first file given on the command line opens.
- [x] Lines break by the widths that cached measures were stretched to in their old lines.

## 8. Keyboard input (done)

Implement `docs/input.md`.
The reasons are in `docs/decisions/0009-keyboard-input-model.md` to `0012-key-matching.md`.

- Key matching by key code, key-up events, ignored key repeat, and release on focus loss.
- Note values typed as a sequence, with the status area.
- The octave per staff, and `Up` and `Down` with and without `Shift`.
- Accidentals, and chords by held keys.
- Check by hand that fast melodies with octaves and accidentals do not turn into chords by mistake.
  If they do, change the chord keys before building the rest.
- Rests, hold, ties and slurs.
- Cursor keys, staff and voice changes, and delete keys.
- Tuplet groups in `Voice`, `DocumentParser` and the layout.

## 9. Stem directions (done)

- Voices 1 and 3 have their stems up, and voices 2 and 4 down, where more than one voice of a staff has notes.
  A voice alone in its measure has its stems by the usual rule: down from the middle line up.
  See `docs/decisions/0026-four-voices-per-staff.md`.
- Ties and slurs follow the stems: above the notes when the stems are down.
  With more than one voice, they go on the side of the stems instead, away from the other voice.
  See `docs/decisions/0030-stem-directions.md`.
