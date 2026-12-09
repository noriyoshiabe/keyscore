# 0054. Draw the serif tab clefs of Bravura, and center the clefs of a column

Status: accepted.
Date: 2026-12-09.

## Context

The tab staff drew the tab clefs of SMuFL, `6stringTabClef` and `4stringTabClef`, which are sans-serif (`0053`).
Bravura also has serif tab clefs, `6stringTabClefSerif` and `4stringTabClefSerif`, as optional glyphs in the private use area.
The serif ones match the serif digits of the frets and the time signatures better.

A column of the layout aligns the origins of its elements, and the origin of a clef was the left of its glyph.
So clefs of different widths stood with their left edges in a line.
The tab clef is much narrower than the treble clef above it, and looked pushed to the left.

## Decision

- The tab staff draws the serif tab clefs of Bravura.
- A clef has its origin in the middle of its glyph, so the clefs of a column stand centered on one line.
  This holds for every clef, in the system header and in a measure.

## Alternatives

- Keep the sans-serif clefs, which every SMuFL font has.
  Keyscore draws only Bravura, and a setting can bring the sans-serif ones back later.
- Center only the tab clef on the clef above it.
  It would be a special case for one element, and clefs of slightly different widths on other staves, such as a treble and a bass clef, would still stand by their left edges.

## Consequences

- A font other than Bravura may not have the serif clefs, and would need the sans-serif ones.
- The treble and the bass clef of a grand staff move by a fraction of a staff space, so that their middles agree.
