# Roadmap

This is the planned order of work.
Each step keeps all tests passing.
Snapshots should not change unless the step is meant to change the output.

When a step is done, add `(done)` to its heading and keep the step.
Update `docs/design.md` in the same commit.
Do not renumber the steps that are done or in progress.
Other notes refer to them by number.
Steps that have not started may be renumbered to fit a new step between them.
Then fix every note that refers to a moved step, such as "step 19", in the same commit.
Use letters, such as `10a` and `10b`, only to split one step into parts.
Add the steps of a new phase after the old ones, and keep the old ones.

When something new comes up during a step:

- A bug goes into the "Bug fixes and refactoring" step at the end of the current phase, unless it is urgent.
- Work that belongs to a step that has not started goes into that step.
- Anything else goes into "Later".

At the last step of each phase, go through "Later" and move what is due into the steps of the next phase.
If the file gets long, shorten each finished step to one line.
Git history keeps the full text.

## Phase 1: steps 1 to 9

The core pipeline, the page layout and the keyboard input.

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

## Phase 2: steps 10 to 16

Goal: enter a short piece from the start, save it, and open it again.
Tablature comes in this phase as a first version, so its feel can be tried early.

## 10. Save to MNX (done)

Step 10 is split in two.
10a saves the model as it is.
10b changes the model so that a saved file opens as the same document.

## 10a. Save to MNX (done)

- Move the rules that cut events into written note values and rests out of `LayoutPlan`, into `RhythmSpelling`.
  `LayoutPlan` and the writer both use it.
  The output must not change.
- Read ties and slurs from MNX.
- Convert a `Document` to `MNX`, and write it with the existing `dump`.
  Write the pieces that `RhythmSpelling` gives, with ties between them, and the rests that fill gaps.
- A tuplet that crosses a barline is written as one tuplet in each measure, and is read back as separate tuplets.
  MNX cannot write a tuplet across a barline.
- Add a round-trip test: read, write, and read again.
  The drawing must not change.
  Run it on every example in `tests/MNXExamplesTest.cpp`, and on the documents of the snapshot tests.
- Until 10b, a note across a barline comes back as tied notes, and the rests that fill gaps come back as rests in the document.
  So the documents are equal only from the second save on.
  10b makes the first read equal.
- Elements that `DocumentParser` skips, such as grace notes, are lost on save for now.
  Note this in `docs/design.md`.
- MNX has no tablature yet.
  Keep the writer open to vendor data in `_x`, which step 13 will likely need.

## 10b. Rhythm spelling, tie chains and implicit rests (done)

Notes and rests are written by notation rules, as Dorico does.
There is no way to force how a duration is written.

- `RhythmSpelling` splits notes and rests by the beat, by the usual classical rules.
  For example, in 4/4 a note does not cross the middle of the measure.
  Beams are not part of this step.
- Notes tied in every note of a chord are one event.
  `T` makes the event before the cursor longer.
  `Note::tied` stays for ties on some notes of a chord.
- Rests are not stored.
  `Space` inserts empty time, and the layout draws it as rests.
  `Backspace`, `Delete` and the cursor keys work on the rests as drawn.
- The document keeps its number of measures.
  The measures that its events reach can make it longer.
- Reading MNX joins tied notes into one event and turns rests into empty time.
  A saved file then opens as the same document, and the round-trip test checks that the documents are equal.
- Update `docs/input.md`, and add decision records.
  They supersede parts of `0014` and `0024`.

## 11. New, open and save (done)

- Commands to make a new document, open a file and save, with their keys in `docs/input.md`.
- Ask before closing a window with unsaved changes.
- A new document starts with one part and one staff.
  Its clef, key and time signature are fixed for now.
  Step 15 lets the user change them.

## 12. Show every page (done)

- The window scrolls through all pages.
- Revisit `docs/decisions/0018-page-size.md`: decide whether the page keeps the window size or takes a paper size.
  Pages are now A4 paper. See `docs/decisions/0043-pages-on-paper.md`.

## 13. Tablature design (done)

Discuss in the project, then write `docs/tab.md` and decision records, as was done for `docs/input.md` before step 8.
No code in this step.

- Aim to cover what a printed band score uses.
- The model: string and fret for each note, tunings, and whether a tab staff is tied to a standard staff or can stand alone.
- Saving: decide what goes into vendor data in `_x`.
  MNX added `tab` and `stringConfigs` in late 2026, so only the staff notation and the techniques need it.
- Input: how to type frets, since the digit keys already type note values.
  How strings and frets are chosen for notes entered by pitch.
- Techniques, such as hammer-on, pull-off, slide, bend and vibrato: list them, and decide which come in step 14 and which come later.

## 14. Tablature, first version (done)

Build the first version of `docs/tab.md`, so the feel can be checked by hand.
The reasons are in `docs/decisions/0048-tab-positions-on-notes.md` to `0051-string-assignment.md`.
Step 14 is split in three: 14a reads and saves the model, 14b draws it, and 14c enters it.
No techniques.
The order after this step is in `docs/tab.md`.

## 14a. Tablature in the model and in MNX (done)

- Move the MNX commit in `cmake/Resources.cmake` to one with `tab` and `stringConfigs`.
- Tab positions on notes, tunings and the octave transposition on parts, with the presets of `docs/tab.md`.
- The notation of a staff: `standard`, `tab` and `both`.
- Read and write `tab`, `stringConfigs`, the part transposition and the notation, and add them to the round-trip test.

## 14b. Drawing tablature (done)

- A key in debug builds to change the notation of the staff of the cursor, until there is a command for it.
  It gives a part without a tuning the guitar preset.
- Draw the tab staff: lines, tab clef and frets.
- Draw its rhythm: stems with flags, circled frets for half and whole notes, dots and rests.
  Beams and tuplet brackets on it come with beams.

## 14c. Entering tablature (done)

- Rows for the cursor, and `Tab` between the rows of a `both` staff.
- `Q` before the digits of a note value on every row.
- Fret input on a tab row.
- String assignment for notes entered by pitch.
- `Shift` + `Up` and `Down` on a tab row to move a note to another string.

## 15. Structure editing (done)

Step 15 is split in two.
15a frees `Shift` with letters for the commands of 15b, and 15b adds those commands.
Their keys are meant to last until a review of the keys.
See `docs/decisions/0059-accidental-keys-and-shift-commands.md`.

## 15a. Accidentals before the note name, and commands on `Shift` (done)

- An accidental is a key before the note name: `0` a natural, `-` a flat, `^` a sharp, `=` on a US keyboard.
  The same key twice makes a double accidental.
- Modifiers with a note name no longer give accidentals.
- Hold, slur and the next voice move to `Shift` + `H`, `S` and `V`.
  The key for the voice before is removed.
- While a chord is open, a note name with `Shift` is entered as without it.
- See `docs/decisions/0059-accidental-keys-and-shift-commands.md`.

## 15b. Time signatures, key signatures, clefs and barlines (done)

- `Shift` + `M`, `K`, `C` and `B` open a field in the status area for the time signature, the key signature, the clef and the barline, as the popovers of Dorico do.
  The keys typed in it show there.
  `Enter` confirms it, `Esc` cancels it and `Backspace` takes back the last key.
- The time signature is typed as `3` `/` `4`.
- The key signature is the name of the major key, with the accidental keys before it, such as `-` `E` for E flat major.
- The clef is `G`, `F`, `C` or `P`, with the line as a digit after it if needed, such as `C` `4` for the tenor clef.
- The barline is `R` for a regular one, `D` for a double one and `F` for a final one.
- A time signature and a key signature go to the start of the measure of the cursor, for all parts.
  A clef goes to the time of the cursor, on the staff of the cursor.
  A barline is the first one at the cursor or after it.
- A change entered again at the same place takes the place of the old one.
  A change to what is already in effect before it removes the change.
- An open chord is finished first.

## 16. Bug fixes (done)

Check a bug off when it is fixed.

- [x] Stems and flags are drawn outside the bounding boxes.
  A flag can hit the next note, and only the gap between systems keeps them from being cut off.
  See `docs/decisions/0062-stems-in-the-bounding-boxes.md`.
- [x] `ChordCommand::description` still has a `PROVISIONAL` debug text.
  Descriptions are now traced by category. See `docs/decisions/0061-debug-output-by-category.md`.
- [x] The status bar does not say why a key was refused.
  See `docs/decisions/0027-filling-tuplets.md`.
- [x] A save loses the owner, the ACLs and the extended attributes of the file, such as the tags of the macOS Finder, and breaks hard links.
  See `docs/decisions/0065-keep-attributes-and-hard-links.md`.
  Linux and Windows wait for the checks on those systems in "Later".
- [x] A file opens only if it passes the MNX schema, which allows no property that it does not know.
  A file with a newer MNX feature does not open at all.
  Read leniently: do not validate on load, or only warn, and keep the validation of saved files in the tests.
  `MNX::load` must then also catch the exception for an unknown content type.
- [x] An error in a file does not say where it is.
  Add the part and the measure to the errors of `DocumentParser`.

## Phase 3: steps 17 to 26

Goal: enter a song with several parts, such as guitar and bass, from the start to the end, in a score that reads well.

## 17. Keys of a piano keyboard (done)

Implement the keys of `docs/input.md` and `docs/tab.md` that this step names.
The reasons are in `docs/decisions/0066-piano-key-map.md` to `0068-piano-keys-by-place.md`.

- Match the note keys by their place on the keyboard, with tables of native key codes for macOS and Linux.
  Windows follows with the checks of step 54.
- The home row and the row above as a piano keyboard, from C in the octave of the staff, on standard and tab rows.
  Remove the note names on the letters.
- Spell the pitch of a note key by the rules in "Spelling" in `docs/input.md`, and spell frets by the same rules.
- `-`, `^` and `0` change the spelling of notes already entered, instead of coming before a note.
- `<` and `>` move the octave, instead of `Shift` + `Up` and `Down` on a standard row.
- `Tab` is the tie, and `Alt` + `Up` and `Down` move between rows.
- Update the keys in `README.md`.
- Check by hand that fast melodies and chords feel right, on JIS and US keyboards if possible.

## 18. Beams (done)

Step 18 is split in five.

## 18a. Beams on the five-line staff (done)

- Beams by the beats of the meter.
  The split of notes by beat came in step 10b.
- See `docs/decisions/0070-beams-by-the-beats.md` and `0071-place-beams-after-the-columns.md`.

## 18b. Beams on the tab staff (done)

- The same beams, on the stems of the frets.
- A note without a tab position draws nothing on the tab staff, so it breaks the beam there, as a rest does.

## 18c. Tuplet brackets with beams (done)

- Only the number, without a bracket, for a tuplet whose notes are all joined by one beam.
- Tuplet brackets on the tab staff.
- See `docs/decisions/0072-tuplet-numbers-at-beams.md`.

## 18d. A minimum gap between columns (done)

- A minimum gap between columns, so that a flag that no beam takes away does not touch the next note.
  See `docs/decisions/0062-stems-in-the-bounding-boxes.md`.

## 18e. Spacing by the golden ratio (done)

- The distance after a note follows its duration by the golden ratio, so that eighths and 16ths can be told apart.
- The shortest note of all voices and parts sets the distance, and accidentals widen it only when they do not fit.
- Stretched lines keep the ratio.
- See `docs/decisions/0074-golden-ratio-spacing.md` and `0075-stretch-distances.md`.

## 19. Parts (done)

Step 19 is split in five.

## 19a. Parts in the model and in MNX (done)

- A name and a short name on a part, read and written as `name` and `shortName` of MNX.
- Methods of `Document` to add a part at a place, to remove one and to move one.

## 19b. The start of a system (done)

- A line at the left of each system that joins all staves.
- A brace for the staves of a keyboard, and a bracket for a five-line staff with its tab staff.
- Barlines that go through the staves of a part.

## 19c. The names of parts (done)

- The text font Edwin.
- The name of each part at the start of the first system, and the short name at the others.
  A piece with one part shows no name.
- Parts with the same name are numbered when they are drawn, such as "Guitar 1" and "Guitar 2".

## 19d. Commands for parts (done)

- `Shift` + `P` and `Shift` + `O` open a field to add a part under or above the part of the cursor: guitar, bass, vocals or keyboard.
- `Alt` + `Shift` + `Up` and `Down` move the part of the cursor, and `Backspace` or `Delete` with them removes it.
- `Shift` + `I` opens a field to change the instrument of a part, with its tuning.
- Each is a method of `Editor` of its own behind the field, so that the command search of step 22 can offer it.

## 19e. Commands for the notation (done)

- `Shift` + `N` opens a field to choose the notation of a staff.
- A change of tuning keeps the pitches, and chooses the frets again.
- Remove the debug key of step 14b.

## 20. Range selection, copy and paste: design

Discuss in the project, then write the design and decision records, as was done for `docs/input.md` before step 8.
No code in this step.

- The keys to select a range and to extend it, on `Shift` with the arrows, and to choose one note in a chord.
- Whether a paste inserts and moves the later events back, as notes do, or writes over them.
- Ranges across tuplets, voices, staves and parts.

## 21. Range selection, copy and paste

Build the design of step 20.

## 22. Command search

- `/` while nothing is being typed opens a list of the commands, as in Claude Code.
  Typing narrows it, and the chosen command runs.
- A command that has a key shows it next to its name, so that the keys are learned on the way.
- The list comes from the same actions as `keyMap`, and has commands without keys too, such as one to add a guitar.
- Discuss first how the list looks, which commands show in which state, and how to search in Japanese.
- It comes before the steps that add many commands that are hard to give keys.

## 23. The structure of a piece

- Pickup measures, which are shorter than the time signature, at the start of the piece and of a section.
  A key change before a pickup inside the piece stands inside a measure.
  With shorter measures, a new time signature could leave the later time signatures and key signatures at their times, as Dorico does, if needed.
  See `docs/decisions/0060-fields-for-structure.md`.
- The other barline types, such as dashed, dotted and heavy, which are drawn as regular barlines for now.
- Repeat barlines, which MNX keeps apart from the barline types, and first and second endings.
- Jumps: D.S., D.C., coda, segno and fine.
- Rehearsal marks and measure numbers.
- A command to insert or remove time in every voice at once, such as to bring the notes back to their measures after a time signature changes.

## 24. Collisions between voices

- Notehead offsets and rest positions when voices of a staff meet.

## 25. Tablature, second version

Step 25 is split in two.
25a designs the techniques and the tunings, and 25b builds them with the rest of the tab staff.

## 25a. Techniques and tunings of tablature: design

Discuss in the project, then extend `docs/tab.md` and write decision records, as was done in step 13.
No code in this step.

- How to enter each technique of `docs/tab.md`, such as bends with their amounts, hammer-ons, slides, dead notes and palm mutes.
- How each is kept in the model and saved in MNX, likely in vendor data in `_x`.
- How bends are written on the standard staff.
- Tunings a half step or a whole step down, tunings typed by the user, and a capo: how to enter them, and how the score names them.
- A choice for each part of how such a tuning is written.
  The default is as it is played, such as E for the open string that sounds E flat, as Japanese band scores do.
  The other is as it sounds.
- Whether a part can be tuned down after its notes are entered, keeping the frets instead of the pitches.

## 25b. Tablature, second version

Split into more lettered steps when it starts, if it is large.

- Settings for no rhythm in `both`, tied frets in parentheses and double stems for half notes.
- The techniques of step 25a, in the order of `docs/tab.md`.
- The tunings and the capo of step 25a, written as they are played or as they sound.
  Written as played, a part has a transposition that is not by octaves, and a key of its own from the key of the piece.
  This replaces `docs/decisions/0052-octave-transpositions.md`.

## 26. Bug fixes and refactoring

- Fix the bugs found in this phase.
- [ ] The ledger lines of neighboring 16ths and shorter notes touch.
  See `docs/decisions/0073-minimum-gap-between-notes.md`.
- Review the code added in this phase, and refactor where it has grown.
  `Controller` and `Editor` are likely candidates after steps 17 and 19.

## Phase 4: steps 27 to 34

Goal: write a band score with vocals, guitar, bass and drums.

## 27. Drums

- A percussion staff, with the instruments of a drum kit on its lines and spaces, and their noteheads.
- Read and write the notes of a drum kit, which `DocumentParser` skips now.

## 28. Chord symbols

- Chord symbols over the staff, and chord diagrams for guitar.

## 29. Slashes, repeated measures and multimeasure rests

- Slash notation for rhythm parts.
- Measure repeat signs.
- Multimeasure rests.

## 30. Markings

Split into lettered steps when it starts.

- Articulations, dynamics and hairpins, tempo, lyrics and grace notes.
- Fermatas, octave lines such as 8va, and glissandos.
- Text on a staff and on a system.
- A Japanese font next to Edwin, and a field that takes text from an input method.
  The names of parts can then be typed too.

## 31. Transposing instruments

- The transpositions and the keys of parts from step 25b, for instruments such as a clarinet or a saxophone.
- A switch between written and sounding pitch.

## 32. Distances between staves

- Distances between staves from what they hold, as LilyPond does, instead of fixed gaps.
  For example, notes on ledger lines under a five-line staff push the tab staff under it down.

## 33. More of the review of the keys

- A key for the voice before, and whether a note value always starts with `Q`.
- Uses for the free plain letters `Z` `X` `C` `V` `B` `N` `M` `R` `I`.
  See `docs/decisions/0059-accidental-keys-and-shift-commands.md` and `0066-piano-key-map.md`.

## 34. Bug fixes and refactoring

- Fix the bugs found in this phase.
- Review the code added in this phase, and refactor where it has grown.
  `Layout.cpp` is a likely candidate.

## Phase 5: steps 35 to 49

Goal: listen to a score to check it, print it, and exchange it with other software.

## 35. Reading MNX, and what a save loses

- `DocumentParser` keeps its place in `current*` members, so the order of its steps is not seen in the code.
  Pass the context of a part or a measure explicitly instead.
- Notation is skipped in two places: `MNX.cpp` drops the content of a tuplet other than events, and `DocumentParser` skips the rest.
  Let `MNX` follow the file, and decide what to skip only in `DocumentParser`.
- Shape the reader so that the MusicXML reader of step 36 can share it.
- A save loses what Keyscore does not read, such as layouts and the vendor data of others.
  Decide whether to keep it or to warn when such a file opens, and build that.

## 36. MusicXML

- Read and write MusicXML, by converting it to and from a `Document`.
  MNX stays the format of Keyscore.

## 37. Playback: design

Discuss in the project, then write decision records.
No code in this step.

- Playback turns the score into a stream of MIDI events, and sends it to a synthesizer in the app or to an external MIDI device.
- The synthesizer in the app is FluidSynth, behind a small interface.
- Choose the SoundFont that comes with the app, by its sound, size and license.

## 38. Playback

- Build the design of step 37: FluidSynth, and output to external MIDI devices with RtMidi.

## 39. Export

- MIDI.
- Audio, from the synthesizer in the app.
- Images of a range or a page, as PNG and SVG.

## 40. MIDI keyboard input

- Enter notes from a MIDI keyboard, with RtMidi.

## 41. Printing and PDF

- Print, and export PDF.
- A setting for the paper and the staff size, likely saved in the file.
- Headers and footers: the title, the composer and the page numbers.

## 42. Layout control

- System breaks and page breaks set by the user.
- Moving items by hand.
- Breaking and joining beams by hand, and the groups of beats in a meter, such as 2 + 3 in 5/8.
  See `docs/decisions/0070-beams-by-the-beats.md`.
- Hiding empty staves.

## 43. Parts

- Print and export each part on its own.

## 44. Transposing a range

- Transpose the selection or the whole piece by an interval.

## 45. Zoom

- Zoom keys, and a horizontal scroll for a page wider than the window.
  The pages fill the width of the window until then.

## 46. Menus, key settings and help

- A menu bar, made from the same actions as `keyMap` and the command search of step 22, for the conventions of macOS.
  The menu bar is in the window on Windows and Linux, and at the top of the screen on macOS.
  Check that `Alt` alone, which focuses a menu bar in the window on Windows, does not get in the way of `Alt` with other keys.
  Decide whether the app keeps running on macOS when the last window closes.
- A setting to choose the keys, from the same actions.
- A list of the keys as help, and a window for the settings.

## 47. Autosave and recent files

- Save a copy of the document in the background, and offer it after a crash.
- A list of recent files.

## 48. Localization

- English is the base language, and Japanese comes with the release.
- The core writes the text of the status bar, the notices and the warnings of a file, and the app writes the text of its menus and dialogs.
  Decide whether the core translates its text with a catalog of its own, so that another front end than Qt can share it, or gives the front end the kinds and the values to translate.
  The warnings of a file are kept as kinds and numbers for this.

## 49. Bug fixes and refactoring

- Fix the bugs found in this phase.
- Review the code added in this phase, and refactor where it has grown.

## Phase 6: steps 50 to 53

Goal: use Keyscore on real songs, and fix and polish what comes up.
No new features are planned.
A feature that the user test shows the release cannot do without is added in this phase as a new step.
Other features go into "Later" for after the release.

## 50. Code review

- Read the whole code, list what to refactor, and do it.

## 51. User test

- Enter real songs from the start to the end: a song led by guitar, a band song with drums, and a song with vocals and keyboard.
- If needed, ask a few people to try it.
- List the problems that come up, and sort the missing features into those the release needs and those that can wait.

## 52. Fixes and polish

- Fix the bugs of step 51, and polish the feel of the keys and the look of the score.
- Move the ends of beams to sit on, hang from or straddle the staff lines, so that no thin gap is left between them.

## 53. Speed

- Measure large scores, and fix what is slow.
- Debug output that stays small for large scores.
  Print the document, the layout plan and the layout and view trees only when asked, such as by a key in debug builds, instead of on every layout.
  Keep it in `core/` without Qt.

## Phase 7: steps 54 to 57

Goal: release Keyscore under the GPL for macOS, Windows and Linux.
No new features.

## 54. macOS, Linux and Windows

Keyscore is built on one system at a time, whichever the maintainer uses then, with the others in mind.
What can differ between systems, such as keys, files and sound, is checked on all of them here at the latest.

- Build and test with GCC, Clang and MSVC, and check that the snapshots match.
- Check the keys by hand on each system, such as `Alt` + `Shift` with the arrows, `Backspace` and `Delete`.
- A GitHub Actions workflow for macOS, Linux and Windows.
- Keep the extended attributes of a saved file on Linux, and replace it with `ReplaceFileW` on Windows, as `copyfile` does on macOS.
- The native key codes of the piano keys on Windows (`docs/decisions/0068-piano-keys-by-place.md`), MIDI input and output, and audio output.

## 55. Names

- Give the organization name, the organization domain and the bundle ID at build time, as CMake cache variables.
  Their defaults are the names that `main.cpp` sets for `QSettings` now: the organization `abechan0212` under the domain `abechan0212.com`.
  See `docs/decisions/0047-organization-domain.md`.
  Derive the bundle ID of macOS from the same domain, so that the settings and the bundle agree.
  A change of these names moves the settings, so decide them before the release.

## 56. Packages

- macOS: a signed and notarized app.
- Windows: an installer.
- Linux: a package.

## 57. License and documents

- The GPL notice, likely version 3 or later, which also allows code under the Apache License 2.0.
- The notices of what comes with the app, such as FluidSynth, the SoundFont and the fonts.
- A README for users.

## Later

Not in a numbered step yet.
Nothing for now.
