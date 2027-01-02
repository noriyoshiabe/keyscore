# 0078. Draw text as outlines of the font Edwin, which the core reads

Status: accepted.
Date: 2027-01-02.

## Context

The names of parts are the first text in the score.
Lyrics, tempo marks and titles follow.
Bravura has only the symbols of music.
The layout needs the width of a text, and `core/` does not depend on Qt.

## Decision

- The app comes with Edwin, the text font of MuseScore, next to Bravura.
  It is a design like Century Schoolbook, which scores often use, and has the SIL Open Font License, as Bravura has.
- The core reads it with FreeType, as it reads Bravura, and draws a text as the outlines of its glyphs.
  `FontFile` opens both fonts.
- Kerning is left out.
- A character that Edwin does not have, such as a Japanese one, is drawn as a box.
  A Japanese font is added with the lyrics, in roadmap step 30.
- The em of the names of parts is 2 staff spaces, which is 3 mm with the staff size of `0076`.

## Alternatives

- Text through Qt, which finds a font of the system for every character.
  The layout would need a way to measure text that Qt implements, and a score would look different on each computer, as would the snapshots.
- Academico, which the metadata of Bravura names first.
  It is made for Dorico, and comes with no repository of its own to fetch from.
- Shape the text with HarfBuzz.
  It gives kerning and the scripts that need shaping, but is another library, and short names look right without it.

## Consequences

- A score looks the same on every system, and the snapshots hold the outlines of its text.
- `DrawContext` needs no text of its own.
- Names in files from other programs can show boxes until there is a Japanese font.
