# 0077. Draw the start of a system left of its staves, by the staves of each part

Status: accepted.
Date: 2027-01-02.

## Context

A system with more than one staff needs a line that joins its staves, and a brace or a bracket for the staves that belong together.
The names of the parts stand there too.
MNX describes the groups of staves in `layouts`, which Keyscore does not read.

## Decision

- The system draws what stands left of its staves, in an indent before its header.
  The header, the measures and their caches know nothing of it, and only move to the right.
- The indent is part of the width that the line breaker counts for the header.
- The symbol of a part follows from its staves:
  - A part with more than one staff has a brace, as a keyboard has.
  - A part with one staff drawn as a five-line staff and a tab staff has a bracket, as Japanese band scores have it.
  - Other parts have none.
- Barlines go through the rows of a part, and stop between parts.
  The measure draws the pieces between the rows.
- A line joins all rows at the left of a system with more than one row.

## Alternatives

- Put the names and the symbols in the first column of the header.
  The staff lines start at the left of the header, so they would have to start after this column.
- Let the barline of the upper row reach down to the next row.
  Its box would then cover the space between the rows, and a click there would select it.
- Keep the groups in the model, as MNX does.
  It is needed for groups of parts, such as the strings of an orchestra, but no command makes such a group yet.

## Consequences

- Nothing about the symbols is saved, because the staves and their notation give them.
- Groups of more than one part need the model to hold them.
- The staves of all systems start at the same place unless the indent differs, as it does for the full names in the first system.
