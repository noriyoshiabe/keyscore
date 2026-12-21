# 0059. Type accidentals before the note name, and move hold, slur and voice to `Shift`

Status: accepted.
Superseded in part by 0066: `0`, `-` and `^` change the spelling of notes already entered, instead of coming before a note.
Superseded in part by 0067: the tie is `Tab`.
Date: 2026-12-11.

## Context

`0009` gives a note name its accidental by a modifier: `Shift` for a sharp, `Alt` for a flat, and `Ctrl` with them for double accidentals.
It puts the other commands of input on plain letters: `H` for hold, `T` for tie, `S` for slur and `V` for the voice.
`0050` adds `Q` to start a note value.

Roadmap step 15 needs keys to enter time signatures, key signatures, clefs and barlines.
Dorico opens a small text field for each of them with `Shift` and a letter: `Shift` + `M`, `K`, `C` and `B`.
In Keyscore, `Shift` + `C` and `Shift` + `B` are C sharp and B sharp.

In use, a plain letter pressed by mistake, such as `V` or `H`, changes the state of input without being noticed.

The keys of Keyscore will be reviewed once more after roadmap step 16, with a setting to choose the keys.
These keys only have to work until then, and not block a later choice, such as a key map that lays the piano keyboard over the letter keys.

## Decision

- An accidental is typed before the note name, as in Dorico.
  `0` is a natural, `-` a flat and `^` a sharp.
  On a US keyboard, the sharp is `=`, which is on the same place as `^` on a JIS keyboard.
- The accidental applies to the next note name only.
  The same key twice makes a double sharp or a double flat.
  Without an accidental, a note name takes the alter in effect, as before.
- `Shift`, `Alt` and `Ctrl` with a note name no longer give accidentals.
- Hold, slur and the next voice move to `Shift`: `Shift` + `H`, `Shift` + `S` and `Shift` + `V`.
  The key for the voice before is removed.
- `Q` to start a note value and `T` for a tie stay plain letters.
- The other plain letters, which are not note names, do nothing.
- While a chord is open, a note name with `Shift` enters the note as without `Shift`.
- On a standard row, the plain digits still type note values.
- `Shift` + `M`, `K`, `C` and `B` are kept for the time signature, the key signature, the clef and the barline of step 15b.

## Alternatives

- Keep the accidentals on modifiers, and put the fields of step 15 on other `Shift` letters, such as `Shift` + `L` for the clef and `Shift` + `I` for the barline.
  It changes no key, but the letters are hard to remember, and the plain letters stay easy to press by mistake.
- Put the commands on `Ctrl`.
  `Ctrl` is the Command key on macOS, where many letters with it belong to the system or have a meaning that users bring from other apps, such as `Ctrl` + `M` and `Ctrl` + `H`.
  Copy, paste and find will need more of them.
  `Ctrl` stays for the commands of the app and of editing, as each system has them.
- Accidentals after the note name, as in LilyPond.
  A note is entered when its key goes down, so a key after it would change a note already entered.
  `Up` and `Down` already do that.
- `=` for the sharp on every keyboard, as Dorico has it.
  On a JIS keyboard `=` needs `Shift`.
  `0`, `-` and `^` are the three keys from `0` to the right on a JIS keyboard, as `0`, `-` and `=` are on a US one.
- Move every command to `Shift`, `Q` and `T` too.
  A key map that lays the piano keyboard over the letter keys can use the two lower rows: the white keys from `Z` and the black keys from `S` in the row above.
  So `S` and `V` will be notes there, and `H` sits between them, but `Q`, `T` and the digits stay free.
  The note value and the tie are used often, and one key for them is worth keeping.
  `Shift` + `T` stays free, such as for a tempo field as in Dorico.
- Keep a key for the voice before, such as `Alt` + `Shift` + `V`.
  There are four voices, so the next voice reaches any of them in three keys at most.
  It can come back with the review of the keys.
- Start every note value with `Q`, also on a standard row.
  The note value is changed often, and the plain digits were not pressed by mistake.
  The review of the keys can decide it again.

## Consequences

- A note with an accidental needs two keys, and a natural against the key signature needs two keys instead of the note name and `Up` or `Down`.
- `Shift` with a letter is a command, and `Shift` with `Up` and `Down` moves the octave or the string.
  The rule for an open chord keeps a held `Shift` from turning a note name into a command.
- A note name pressed while `Shift` is still down, after `Shift` + `Up`, is no longer a sharp.
- `Alt` and `Ctrl` with a letter are free again.
  `Ctrl` + `Alt`, which is AltGr on many European layouts on Windows, is no longer needed (`0012`).
- `^` and `=` are both in the key map, because keys are matched by key code (`0012`).
  Another layout may need its own key.
- The editor keeps a pending accidental, and the status area shows it.
