# 0055. Draw the stems of a tab staff on the frets

Status: accepted.
Date: 2026-12-09.

## Context

`docs/tab.md` said that the tab staff draws its stems under the staff, and roadmap step 14b drew them so: each stem at a fixed place below the bottom line, whatever its frets.
That was not what the maintainer meant.
The usual form, which LilyPond draws, has the stem on the frets: in the middle of the fret, above or below it.

## Decision

- The stem stands on the middle of the frets.
- Its direction follows the rules of the five-line staff (`0030`), on the lines of the tab staff.
  With one voice, the fret furthest from the middle of the staff decides.
  With more than one voice, voices 1 and 3 have their stems up, and voices 2 and 4 down.
  The tab staff decides on its own, so a note event in `both` can have its stem up on one staff and down on the other, as in LilyPond.
- The stem starts just outside the outer fret on its side, so it does not cross the frets of a chord.
  It is as long as on the five-line staff from that fret, and reaches at least the middle of the staff.
- Flags follow the direction of the stem.

## Alternatives

- Stems under the staff at a fixed place, as built first.
  They do not show which frets they belong to, and the voices of a staff cannot be told apart.
- Stems that follow the five-line staff in `both`.
  A tab staff alone has no five-line staff to follow, and the frets of the tab staff are where a reader looks for the stem.

## Consequences

- The voices of a tab staff have their stems apart, as on the five-line staff.
  Their rests still stand on each other.
- Stems cross the lines of the tab staff, and a stem may pass a fret of another voice.
- Beams on the tab staff will follow the same directions.
