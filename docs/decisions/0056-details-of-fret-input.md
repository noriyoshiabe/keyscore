# 0056. Take back a waiting fret digit, spell a fret with a natural first, and say why a key was refused

Status: accepted.
Superseded in part by 0066: the accidentals before a fret in the measure count for its spelling.
Date: 2026-12-10.

## Context

`0050` decided the fret keys, and `docs/tab.md` gave their details.
Building them in roadmap step 14c left three questions.

- After `1` or `2`, a fret waits for a second digit, and `0050` made any other key confirm it.
  Then `Esc` in hold would enter fret 1 and take out the whole chord with it, which is never meant.
- `docs/tab.md` spelled a fret by the key signature, or else with a sharp, or a flat in a key with flats.
  A white key that the key alters has no spelling of the key, such as the open B string in F major, and a sharp or a flat for it, C flat, reads badly.
- `docs/tab.md` said that the status area tells why a fret past 24 or a move to another string is refused.
  The status bar had no place for such a message.

## Decision

- `Esc` and `Backspace` take back the waiting digit, and do nothing else, as they do with a note value being typed.
  Every other key still confirms the fret first.
- A fret is spelled as `spellPitch` spells a pitch move: the spelling of the key signature first, then the natural, then a sharp, or a flat in a key with flats.
  The accidentals before it in the measure do not count.
- `Editor::notice` holds why the last key did nothing.
  The status bar shows it until the next key.

## Alternatives

- `Esc` confirms the fret, as `0050` said.
  It enters a note that the user wanted to cancel.
- Spell a fret by the accidentals in effect, as a note name is.
  The same fret would be written differently after an accidental earlier in the measure, which `docs/tab.md` does not want.
- Keep the notice until another notice comes.
  A message about an old key would stay next to the state of new keys.

## Consequences

- `1` `Esc` is a way to leave a fret that was typed by mistake.
- The notice can tell why other keys are refused too, such as a note that does not fit in a tuplet, which `docs/roadmap.md` lists as a bug of step 16.
