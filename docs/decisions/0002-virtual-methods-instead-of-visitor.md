# 0002. Use virtual methods instead of visitors for layout elements

Status: accepted.
Date: 2026-10-27.

## Context

`Layout::Visitor` has one method per element type.
`LayoutAligner`, `LayoutDimensioner` and `ViewInflater` implement it, and each element type also has its own `View` class.
Adding one element type, such as a rest, touches about eleven places.

## Decision

- Each element layout derives from `ElementLayout` and implements its own operations: model ID, alignment key, margin, spring, measure, and draw.
- `LayoutAligner` and `LayoutDimensioner` become plain loops that call these methods.
- Elements are measured before they are aligned.
  `measure` sets the bounding box as if the element were at x = 0.
  `LayoutAligner` takes the column widths from these boxes, then moves each element to its column.
  So an element has one place that decides its size, and no separate minimum width.
- One generic `View` holds any `ElementLayout` and calls `draw`.
- Drawing the score is the job of the layouts, containers included.
  `Layout` has a `draw` that does nothing by default, and `StaffLayout` draws the staff lines.
  Views draw only what belongs to the screen: the selection and the cursor.
  So print and PDF can draw the whole score from the layout tree without views.
- Containers such as measure, staff, system and page keep their own classes.
  Their number does not grow.
- `Layout` and `View` stay separate.
  `Layout` holds positions in score units and can be used for PDF and print.
  `View` holds hit testing and repaint areas on screen.

## Alternatives

- Keep the visitors.
  Visitors suit a fixed set of types with a growing set of operations.
  Notation is the opposite: the operations are almost fixed and the element types keep growing.
- Merge `Layout` and `View`.
  This would tie print output to the screen classes.

## Consequences

- A new element type is mostly one new file.
- Operations on all elements, which visitors made easy, now need a method on the base class.
- Selection uses element IDs instead of a visitor over the model.
  A click selects the element under the mouse by its model ID, whatever its type.
  An element that the layout makes up, such as the barline at the end of a measure with none in the document, has no ID and cannot be selected.
