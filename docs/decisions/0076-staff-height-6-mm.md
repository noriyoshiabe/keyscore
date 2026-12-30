# 0076. A staff height of 6 mm

Status: accepted.
Date: 2026-12-30.

## Context

`0043` chose a staff 7 mm high.
The spacing of `0074` takes more room, so a line on A4 paper holds only four measures of quarter notes and three of eighths.

## Decision

- A staff space is 1.5 mm, so a staff is 6 mm high.
- The paper and the margins of `0043` stay.

## Alternatives

- Keep 7 mm until the setting of roadmap step 40.
  Every score would have few measures in a line until then.
- Keep 7 mm and make the distances of `0074` smaller.
  A 16th has almost no free space to give, so the ratio would be lost there first.

## Consequences

- A line holds five measures of quarter notes and four of eighths.
- The pages fill the width of the window, so the notes are about 14 % smaller on the screen, until there is a zoom.
