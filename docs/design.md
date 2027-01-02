# Design

This document describes the code as it is now.
For the reasons behind it, see `docs/decisions/`.
For planned changes, see `docs/roadmap.md`.

## Layers

The code has two layers.

- `core/` holds the model, layout, views and input handling.
  It does not depend on Qt.
  It draws through the abstract `DrawContext` and receives input as core `Event` types.
- The root folder holds the Qt Quick app.
  It only connects Qt to the core.
  `PainterContext` implements `DrawContext` with `QPainter`.
  `QtConverter` converts Qt key and mouse events to core events.
  `MainCanvas` is a `QQuickPaintedItem` that owns one `Controller`.
  It keeps the path of the file, and tells whether the document is modified.
  Its `CanvasResponder` is the `appResponder` of the controller, and turns the actions of files and windows into signals.
  `DocumentWindow.qml` puts it above a status bar, and shows the file dialogs and the error messages for these signals.
  `MainCanvas` passes the wheel and the scroll bar of `DocumentWindow.qml` to the scroll position that `Window` keeps, and tells the scroll bar when the core moves it.
  It asks before a window with changes closes, and `DocumentManager` deletes a window when it is hidden.
  See `docs/decisions/0039-ask-before-closing.md`.
  During a quit, `DocumentManager` sends the quit again when a window that asked closes, so each window with changes asks in turn.
  See `docs/decisions/0040-quit-with-changes.md`.
  `DocumentManager` opens files, creates windows, and forwards files to an already running instance.
  It creates one window for each document, and brings the window of a file that is already open forward.
  See `docs/decisions/0038-file-commands.md`.
  It keeps the place and the size of the last window in `QSettings`, and opens the first window there and each next one a little below and right of the last.
  See `docs/decisions/0046-window-placement.md`.
  The app is the static library `keyscore-app` with its QML module, and `main.cpp` makes the executable.
  With `--keys` or `--grab`, `main.cpp` opens the files on the offscreen platform, types the keys with `keyscript::send`, which gives them the native key codes of a US keyboard, saves the window as an image, and quits, without the local server.
  The messages of its windows go to the log instead, so that they do not take the keys.
  See `docs/decisions/0042-scripted-runs.md`.
  The tests link the same library.

Third-party code is fetched by CMake.
See `cmake/Resources.cmake` and `core/CMakeLists.txt`.

## Model

`Document` is a tree of plain structs in `core/Document.h`.

```mermaid
graph TD
    Document --> TimeTable
    Document --> Part
    Part --> Staff
    Staff --> ClefEvent
    Staff --> Voice
    Voice --> VoiceEvent
    VoiceEvent --> NoteEvent
    NoteEvent --> Note
```

- Time is a `Fraction` of a whole note.
- A `Part` has a name and a short name, which can be empty, and one or more `Staff`s.
  Clefs and voices belong to a staff.
  Every staff has four voices, numbered 1 to 4, which `Document::addStaff` creates.
  An empty voice draws nothing.
  See `docs/decisions/0026-four-voices-per-staff.md`.
  `DocumentParser` creates the staves that an MNX part gives.
  See `docs/decisions/0006-staff-level.md`.
- A `Voice` stores its events by absolute time from the start of the piece, not per measure.
  See `docs/decisions/0001-time-based-voice-storage.md`.
- Rests are not stored.
  The time between note events stays empty, and the layout draws rests there.
  See `docs/decisions/0036-implicit-rests.md`.
- An event stores how long it sounds, as a `Fraction`, and not how it is written.
  `RhythmSpelling` decides the note values and ties.
  See `docs/decisions/0033-durations-without-note-values.md`.
- `TimeTable` holds time signatures and barlines.
  It converts between measure numbers and absolute time.
- `Document` keeps a minimum number of measures, which a new document sets to 1 and `DocumentParser` to the measures of the file.
  `Document::measureCount` is this minimum, or more when the events reach further.
  See `docs/decisions/0034-number-of-measures.md`.
- `Document::keySignatures` holds key signatures by time.
  The system headers draw the key in effect, and a measure draws a key change after its barline, with naturals that cancel the old key.
  See `docs/decisions/0020-key-changes.md`.
- Notes tied in every note are one event, as long as they sound together.
  See `docs/decisions/0037-tie-chains.md`.
- A `Note` with `tied` is tied to the note of the same pitch in the next note event of its voice.
  It is only for a tie on some notes of a chord, or over the edge of a tuplet.
  See `docs/decisions/0024-ties-on-notes.md`.
- A `Voice` holds its tuplets as `TupletGroup`s: a start, an outer length, and a ratio such as 3:2.
  The events inside keep their real durations, such as 1/12 for an eighth of a triplet.
  `shiftEvents` moves the groups with the events.
  See `docs/decisions/0011-tuplet-groups.md`.
- A `Voice` holds its `Slur`s, each from one note event to a later one, named by their IDs.
  See `docs/decisions/0025-slurs-in-voices.md`.
- A `Part` can have a tuning: the written pitch of each string, from string 1, the highest, down.
  It also has a transposition in octaves, -1 for a guitar or a bass, which sound an octave below how they are written.
  `core/Tuning.h` has the presets of `docs/tab.md`, and `core/Instrument.h` the instruments that parts are made from.
  A `Note` can have a tab position, a string and a fret, next to its pitch.
  See `docs/decisions/0048-tab-positions-on-notes.md`.
- A `Staff` has a notation: `Standard`, `Tab` or `Both`.
  The layout draws it as rows, which the rendering pipeline below explains.
  See `docs/decisions/0049-tab-as-staff-notation.md`.
- Children point to their parent with `std::weak_ptr`.
- All changes go through the methods of `Document`: `addStaff`, `setKeySignature`, `insertEvent`, `removeEvent`, `shiftEvents`, `setClef` and others.
  They set parent pointers and record a `ChangeSet`.
  `DocumentParser` and every `Command` use them.
  See `docs/decisions/0005-document-mutation-api.md`.
- A `ChangeSet` is a range of time.
  A change to an event covers the event.
  A change to context, such as a clef, covers the range up to the next change of the same kind.
  A shift covers the range from the shift to the end of the piece.
- `Document::notify` sends the recorded `ChangeSet` to the observers and clears it.
  A command calls it once after all of its changes.
  No observer reads the `ChangeSet` yet.
  The layout finds the changed measures by itself, as the rendering pipeline below explains.

### Context

`ContextResolver` answers what is in effect at a time on a staff: the clef, the key, the time signature and the accidentals.
It reads the document on each call and keeps nothing.
See `docs/decisions/0007-context-resolver.md`.

`MNX` in `core/MNX.h` maps the MNX JSON to C++ structs.
It does not validate a file against the MNX schema, and skips the properties that it does not know, so a file from a newer MNX still opens.
A value of the wrong type, or a property that is missing, is an error that names its place in the JSON.
The tests validate every file that Keyscore saves.
See `docs/decisions/0063-read-mnx-leniently.md`.
### Reading and saving MNX

`DocumentParser` converts `MNX` to `Document`.
The sequences of a staff in a measure go to its voices 1 to 4 in order, and more are skipped.
It reads a tuplet into a `TupletGroup` and the events inside it, with only the events of its content for now.
It reads the pitches of a part with a transposition by octaves in written pitch, and skips other transpositions.
See `docs/decisions/0052-octave-transpositions.md`.
It reads the string config at the start of the first measure as the tuning, and, in a part with a tuning, the notation of each staff from the vendor data of the part.
A tab without a fret gets the fret from the pitch and the string, and a tab that the tuning cannot play is dropped.
It reads a tie to the note of the same pitch in the next event of the voice as `Note::tied`, and a slur to a later event of the same voice as a `Slur`.
The slurs of the notes of a chord to the same event become one slur.
Other ties and slurs, such as ties that let the note ring or slurs to another voice, are skipped.
Then it joins the note events that are tied in every note into one, unless they are on both sides of the edge of a tuplet.
A slur that started or ended on a joined event starts or ends on the event they become.
It skips grace notes, the notes of a drum kit, multi-note tremolos and spaces, but keeps the time that they take.
So the events after them stay in place, and the layout fills the empty time with rests.
It also skips content of a type that it does not know, whose time it cannot know, so the events after it come earlier.
A barline of a type that it does not know becomes a regular one, a staff notation that it does not know becomes standard, and a clef of a sign that it does not know is skipped.

`DocumentWriter` converts `Document` to `MNX`, and `Document::save` writes it with `MNX::save`.
`MNX::save` writes to a file next to the target and renames it over the target, so a failed save leaves the old file.
It follows a link to the file, and gives the new file the permissions of the old one.
On macOS it also gives it the ACLs, the extended attributes, the group and the owner, which the user who saves can keep.
A file with hard links is written in place, so every link has the new content.
See `docs/decisions/0041-keep-links-and-permissions.md` and `docs/decisions/0065-keep-attributes-and-hard-links.md`.
See `docs/decisions/0032-mnx-writer.md`.

- Each voice is written in measures as `spellVoice` gives it, as the layout draws it.
  A note over a barline is written as tied notes, and the rests that fill gaps are written as rests.
  A rest that fills an empty measure is written as a `fullMeasure` sequence.
- The sequences of a staff go in order of its voices, with empty sequences for the voices before.
- The events and notes that a slur or a tie ends on get IDs, numbered in the order they are referred to.
  So the same document is always saved the same.
- A tuplet over a barline is written as one tuplet in each measure, because MNX keeps a tuplet in one measure.
- A tie is written only to an event that starts where the note ends, because the layout draws no tie over a rest.
- Pitches are written as they sound, an octave below the document for a guitar, with the transposition of the part.
  The tuning is written as a string config in the first measure, and tab positions as `tab` on the notes.
  The notation of each staff is written as `"_x": {"keyscore": {"staffNotations": [...]}}` on the part, unless every staff is standard.
- `DocumentParser` reads the rests of MNX as empty time, and joins tied notes into one event.
  So a saved document reads back as it was.
  Only a tuplet over a barline reads back as two tuplets.
- What `DocumentParser` skips is lost: grace notes, the notes of a drum kit, transpositions that are not by octaves, string configs after the start, the vendor data of others, tremolos, beams, articulations, dynamics, lyrics, layouts, the voice names of sequences, and the properties and content that it does not know.

## Rendering pipeline

```mermaid
graph LR
    Document --> LayoutPlan --> Layout["Layout tree"] --> View["View tree"] --> Window
```

1. `LayoutPlan::build` cuts the document into measures.
   For each measure it lists the events of each part, staff and voice, as `NotePlan`s with their own time and note value.
   How a voice is written, in the rules below, is decided by `spellVoice` in `core/RhythmSpelling.h`, which saving also uses.
   See `docs/decisions/0031-rhythm-spelling.md`.
   A note that crosses a barline becomes several pieces of one event, with ties between them.
   A note is also split to show the beats, and into note values, by the rules in `docs/decisions/0035-rhythm-spelling-rules.md`.
   Gaps are filled with `RestPlan`s, which have no ID, because rests are not in the document.
   A whole rest for an empty measure stands in the middle of the measure, while its column stays at the start.
   The rests show the beats too, by the same record.
   The first voice of a staff is filled in every measure, and the others only in the measures where they have events.
   Inside a tuplet, the pieces of a note and the rests in a gap take the note values written in the tuplet, scaled to real time.
   So an empty part of a triplet is drawn as rests of the triplet.
   `joinWithBeams` in `core/Beaming.h` then decides which notes are joined by beams, from the time signature.
   See `docs/decisions/0070-beams-by-the-beats.md`.
   See `docs/decisions/0014-measure-split-in-layout-plan.md`.
   A clef change at a barline goes to the end of the measure before, in front of the barline.
   The clef at the start of the piece goes to no measure.
   A key change goes to the measure where it starts, and the key at the start of the piece goes to no measure.
2. `LayoutInflater` creates a `Layout` object for each element: `MeasureLayout`, `StaffLayout`, `NoteEventLayout`, `RestLayout` and others.
   It copies the time and the note value from the plan, so a layout does not depend on the plan.
   The times in a measure layout are from the start of the measure, so a measure layout does not depend on where the measure is.
   It asks `ContextResolver` for the staff position of each note.
   A note gets an accidental when its alter differs from the one that the key and the notes before it in the measure give.
   A piece of a note after the first, tied from it, gets none.
   `NoteEventLayout` puts the accidentals of a chord into columns, so that close notes do not have their accidentals touch.
   It tells each `NoteEventLayout` whether another voice of the staff is drawn in the measure.
   `NoteEventLayout` decides its stem direction from that, its voice and its notes, and draws one stem and one flag for the chord.
   Ties and slurs go on the side that `NoteEventLayout::curvesAbove` gives.
   See `docs/decisions/0030-stem-directions.md`.
   `StemmedLayout`, the base of `NoteEventLayout` and `TabNoteEventLayout`, has the stem and the flag, which follow the same rules on both rows.
   A `Beam` joins the note events of a row in place of their flags, and gives all of them one stem direction.
   The `StaffLayout` keeps its beams and draws them.
   A note event that a tab staff does not show breaks the beam there.
   A staff gets one `StaffLayout` for each of its rows: a five-line staff for `Standard`, a tab staff for `Tab`, and both, the tab staff under, for `Both`.
   A staff of a part without a tuning draws a five-line staff whatever its notation.
   The row of a tab staff has the time signature, the barline, the rests, and a `TabNoteEventLayout` for each note event of any voice with a tab position.
   Its `FretLayout`s stand on the lines of their strings, centered under the notehead that the five-line staff draws, and the lines stop around them.
   A `TabNoteEventLayout` draws the stem and the flag from the outer fret on the side of the stem, and its frets draw the circle of a half note or longer and the dots.
   It decides the direction of the stem by the rules of `NoteEventLayout`, on the lines of the tab staff.
   See `docs/decisions/0055-stems-on-the-frets.md`.
   A note without a tab position, or on a string that the tuning does not have, draws nothing there.
   The tab staff has no clef changes, key signatures, ties or slurs.
   See `docs/decisions/0053-drawing-tab-staves.md`.
3. `LayoutDimensioner` measures each element with the font metrics.
   It sets the bounding box as if the element were at x = 0.
   The box of a note event holds its stem and its flag, so that its column leaves room for the flag, and its system for the stem.
   See `docs/decisions/0062-stems-in-the-bounding-boxes.md`.
4. `LayoutAligner` puts the elements of all parts in a measure into shared columns (`Alignment`).
   Each `ElementLayout` gives its column with `alignmentKey`, and the space around it with `margin` and `length`, how long a note event or a rest lasts.
   The shortest note or rest that sounds at a column sets the distance to the next column, by the golden ratio.
   The noteheads, the accidentals of the next column and a minimum gap stand inside this distance, and widen it only when they do not fit.
   The gap is the right margin of a note event, and never shrinks.
   See `docs/decisions/0073-minimum-gap-between-notes.md` and `docs/decisions/0074-golden-ratio-spacing.md`.
   A column aligns the origins of its elements, such as noteheads.
   A clef has its origin in its middle, so the clefs of the staves stand centered on one line.
   See `docs/decisions/0054-serif-tab-clefs-centered.md`.
   What stands left of an origin, such as an accidental, is its `leftBearing`, and the largest one sets the `leading` of the column.
   The widest parts left and right of the origins set the width of a column.
   See `docs/decisions/0022-align-element-origins.md`.
   Then `ColumnsLayout::placeColumns` moves each element to the x of its column, places the beams and the ends of their stems, and sizes the staves and measures.
   See `docs/decisions/0071-place-beams-after-the-columns.md`.
   Steps 3 and 4 work on one measure at a time, and a measure layout does not read other measures.
5. `LayoutInflater` makes a `SystemHeaderLayout` for the start of each measure.
   A header shows the clef and the key signature of each staff in effect at that time, aligned in columns like a measure.
   A header element has the ID of the event in effect, so a click on it selects that event.
   The row of a tab staff shows only the tab clef, which has no ID.
   Headers are reused by `systemHeaderLayoutKey`, as measures are, which the end of this section explains.
   See `docs/decisions/0016-system-header.md`.
6. `LineBreaker` decides which measures go in each line, from the widths of the measures and the headers, and the width between the page margins.
   It fills each line in turn with the measures that fit.
   A measure with a key change has a second layout without the key signature, for the start of a line, where the header shows the new key.
   The breaker takes both widths.
   A line before a line that starts with a key change ends with a `SystemCourtesyLayout`, the courtesy key signature.
   The breaker adds its width, and gives up measures from the line until it fits.
   Its row of a tab staff is empty, and only the lines go on there.
   See `docs/decisions/0020-key-changes.md`.
7. Each line becomes a `SystemLayout`: the header of its first measure, then its measures, and the courtesy key signature if it has one.
   They stand after an indent, in which the system draws the `PartStart` of each part: a brace or a bracket, and the name of the part.
   `shownPartNames` gives the full names for the first system and the short ones for the others, and numbers parts with the same name.
   `TextFont` gives the widths and the outlines of the text.
   See `docs/decisions/0078-text-font.md`.
   The system also draws the line that joins its rows, and `MeasureLayout` the pieces of the barlines between the rows of a part.
   See `docs/decisions/0077-start-of-a-system.md`.
   `SystemLayout::justify` multiplies the distances of every line but the last by one factor, so the line fills the width between the page margins with its indent.
   `SystemLayout::arrange` places the header and the measures side by side.
   The rows of the staves of a measure stand one under the other, each 6 staff spaces under the bottom line of the row above.
   The tab staff of a staff in `Both` stands 5 staff spaces under its five-line staff.
   See `docs/decisions/0017-line-breaking.md` and `docs/decisions/0075-stretch-distances.md`.
8. `LayoutTieConnector` finds where each tie starts and ends, in the coordinates of the systems.
   It walks the note events of each voice in order.
   A tie between pieces of one note event ends on the same note of the next piece.
   A tie in the document ends on the note of the same pitch in the next note event, and a rest or another pitch ends it without a tie.
   A tie goes on the side of the note event where it starts.
   `LayoutSlurConnector` then finds the first piece of the start event and the last piece of the end event of each slur.
   A slur goes below only when every note event under it has its curves below, and above otherwise.
   Its ends clear the noteheads, or the ends of the stems on the side of the stems.
   A slur over a line break becomes two halves, as a tie does.
   `LayoutTupletConnector` finds the note events and rests of each tuplet on each row, and puts a bracket with its number above them.
   A tuplet with a beam of its own gets only the number, at the beam.
   See `docs/decisions/0072-tuplet-numbers-at-beams.md`.
   A tuplet over a barline keeps one bracket, and over a line break it is written in parts, with the number in the first.
   A tie over a line break becomes two halves, one in each system.
   `SystemLayout` draws the ties, the slurs and the tuplet brackets.
   See `docs/decisions/0015-elements-across-measures.md`.
   `SystemLayout::fitConnections` then grows the box of each system over them.
   The systems stand one under the other in a `PageLayout`, inside the page margins.
   Each stands 2 staff spaces under the box of the one before, and its top line at least 8 staff spaces under the bottom line of the one before.
   A system that does not fit goes to a new page, and the pages stand one under the other.
   The size of a page and its margins come from the `PageFormat` given to `LayoutInflater::inflate`, which is A4 paper in the app.
   See `docs/decisions/0043-pages-on-paper.md`.
9. `ViewInflater` creates one `View` per `Layout`.
   Pages, systems, measures and staves get `PageView`, `SystemView`, `MeasureView` and `StaffView`.
   A system header and a courtesy key signature also get a `MeasureView`.
   Every element gets an `ElementView`.
10. `Window::layout` runs steps 1 to 9 with the `PageFormat` of the window, and places the views.
    The views place their children where the layouts say.
    The `RootView` covers all pages.
    `Window::setWindowSize` sets the number of pixels per staff space, so that the pages fill the width of the window.
    A resize does not lay out the score again.
11. `Window::draw` walks the view tree of the pages in sight, from the scroll position that `Window` keeps.
    See `docs/decisions/0044-scroll-in-the-core.md`.
    Each view asks its layout to draw itself, then draws what belongs to the screen only: the selection and, in `StaffView`, the cursor.
    With `Window::showsPaper`, the window draws a gray ground, and each `PageView` a white sheet with a shadow under its page.

The pipeline runs again after every document change, but it reuses the measure layouts that have not changed.
For each measure, `LayoutInflater::measureLayoutKey` writes out everything that steps 2 to 4 build the measure layout from.
`LayoutCache` keeps the measure layouts of the last run by these keys.
A measure whose key was in the last run reuses that layout, and skips steps 2 to 4.
See `docs/decisions/0019-measure-layout-cache.md`.

The elements of a staff, such as clefs, barlines and note events, derive from `ElementLayout`.
They give their model ID, alignment key, margin and length, and measure and draw themselves.
`LayoutDimensioner` and `LayoutAligner` are plain loops over these methods.
A new element type is mostly one new `ElementLayout` class, plus its creation in `LayoutInflater`.
See `docs/decisions/0002-virtual-methods-instead-of-visitor.md`.

### Units and coordinates

- A container layout, such as a system, a measure or a staff, has a `position` in its parent.
  Its bounding box is in its own coordinates.
- An element layout keeps its `position` at zero.
  Its bounding box is in the coordinates of its staff, or of its parent element.
  It draws from its origin, which is `leftBearing` right of the left of the box and `baseline` above its bottom.

- Layout and views use staff spaces.
  One staff space is the distance between two staff lines, and is 1/4 of the font em.
  `MusicFont` converts font units to staff spaces.
- The y axis points up.
- In a staff, the top line is at y = 3.
  A five-line staff has its lines 1 staff space apart, down to y = -1.
  A tab staff has its lines 1.5 staff spaces apart, from string 1 down.
- Only `Window` converts to pixels.
  `Window::pixelPerEM` is the number of pixels per staff space, despite its name.

## Input

```mermaid
graph LR
    Qt["Qt event"] --> Event --> Window --> Responder["Responder chain"] --> Controller --> State --> Editor --> Command
```

- `Window` dispatches events to the view under the mouse, or along the responder chain for keys.
  The chain goes to `Controller`, and then to `Controller::appResponder`, which the app sets.
- `Controller` maps keys to `Action`s with `keyMap`, and passes them to the current `State`.
  Every key is in `keyMap`, the keys of files and windows too.
  `Controller` sends the actions that need the app, such as `ActionSave`, along the chain to `appResponder`.
  See `docs/decisions/0038-file-commands.md`.
- A note key is found by its `KeyPlace`, its place on the keyboard, and not in `keyMap`.
  `qtconv::keyPlace` finds the place from the native key code, with a table for macOS and one for Linux.
  See `docs/decisions/0068-piano-keys-by-place.md`.
- `Controller` also keeps the note keys that are down, by their places.
  A key-up does not go through `keyMap`.
  It goes to `State::noteUp` with the place alone, so the modifiers at that moment do not matter.
  Auto repeat is ignored for note keys.
  When the canvas loses focus, the key-ups of the held keys never arrive, so `MainCanvas` calls `Controller::releaseAllKeys`.
- `Controller` notifies its observers once after each input, so the status bar follows changes inside a state too.
- `State` decides what an action means in the current mode.
  The base class does what every state does, such as undo, and each state overrides what differs.
  `NormalState` begins a chord with a note key.
  `ChordState` holds the note keys of the open chord that are down.
  More note keys add to the chord, and when all of them are up, the chord is finished.
  In hold, which `Editor::hold` keeps, the chord stays open until `Enter`, and `Esc` takes it out with `Editor::cancelChord`.
  `NoteValueState` holds the keys of a note value being typed, and the error when confirming them failed.
  A digit or `Q` starts it, but on a tab row only `Q` does, because `Controller` passes the digits there to it only while it is the state.
  Otherwise the digits on a tab row go to `State::fret`.
  `Controller` keeps the first digit `1` or `2` of a fret as `waitingFret`.
  Before the next key it passes the fret of one or two digits on, and then does the key as usual.
  So `Enter`, `Up` and `Down` confirm the fret first, and `Esc` and `Backspace` only take it back.
- `Shift` + `M`, `K`, `C`, `B`, `P`, `O` and `I` open a field with `State::openField`, and `FieldState` holds its keys.
  While it is the state, `Controller` passes it the keys as characters, without `keyMap`, so that every key is text.
  `core/StructureInput.h` reads the keys, and `FieldState` calls `Editor::setTimeSignature`, `setKeySignature`, `setClef` or `setBarline`.
  They find the place for the cursor, and put the value there, or remove the one there when the value is already in effect before it.
  See `docs/decisions/0060-fields-for-structure.md`.
  `TimeSignatureCommand` moves the time signatures, key signatures and barlines after it to the times of their measure numbers in the new time.
  `KeySignatureCommand`, `BarlineCommand` and `ClefCommand` put or remove one at a time.
  The fields for parts call `Editor::addPart`, `removePart` and `setInstrument`.
  The last two can refuse, and the field shows why.
  `AddPartCommand`, `RemovePartCommand`, `MovePartCommand` and `InstrumentCommand` keep the parts and staves that they take out, so that undo and redo bring back the objects that other commands hold.
  See `docs/decisions/0079-commands-for-parts.md`.
- `Controller` takes a note key with `Shift` as without it while `ChordState` is the state, so a `Shift` still down from `<` or `>` does not turn it into a command.
- `NormalState::fret` enters a chord of one note and finishes it at once, unless hold is on.
  `ChordState::fret` adds the note to the open chord, in place of a note on the same string.
  `fretPitch` in `core/PitchSpelling.h` spells the pitch of the string and the fret with `usualPitch`, which follows "Spelling" in `docs/input.md`.
- `Editor::notice` says why the last key did nothing, such as a fret past 24.
  The status bar shows it, and `Controller` clears it at the next key.
  See `docs/decisions/0056-details-of-fret-input.md`.
  `parseNoteValue` in `core/NoteValueInput.h` reads the keys, with a tuplet ratio after `/`.
- `Controller::statusText` writes the input state for the status bar.
  `MainCanvas` gives it to QML as the `status` property, and `DocumentWindow.qml` shows it under the score.
  See `docs/decisions/0021-status-bar-in-qml.md`.
- A click on an `ElementView` selects its element by the model ID.
  The pieces of a split note have the same IDs, so they are selected together.
  Elements that the layout makes up, such as rests, have no ID and cannot be selected.
- `Editor` holds the selection as element IDs, the `Cursor` and the chosen note value.
  A `Cursor` is a part, a staff and a voice, as indices, a time, the kind of row and a string.
  `rowsOf` gives the rows of a staff, for the layout and the cursor.
  `Editor::cursorRow` gives the row that the cursor is on: the kind that the cursor keeps if the staff has that row, and its only row otherwise.
  So a change of notation needs no change of the cursor.
  `Editor::cursorString` keeps the string within the strings of the tuning in the same way.
  `StaffView` draws it as a blue line on its row, left of the column of the note or rest at its time, or of the barline at the end of the measure.
  On a tab row it also draws the line of the string again in the color of the cursor, with the gaps around the frets.
  It does so in the measures from the chord that `Shift` + `Up` and `Down` act on to the cursor, so the note that they move is on the line, also from the start of the next measure.
  Between columns, such as after an eighth rest entered in a measure that is still drawn with a whole rest, it stands between the columns before and after by the time.
  So the cursor is seen to move on every entry, by steps that do not depend on the widths of the glyphs.
  It runs `Command`s and keeps the undo and redo stacks.
- A `Command` changes the document through the `Document` methods and can undo the change.
  `ChordCommand` inserts a chord at the cursor and shifts the later events of the voice back.
  While the chord is open, `Editor::openChord` holds the command.
  Notes added to it, and moves of the notes whose keys are down, change the chord inside the command, so a chord is one undo step.
  With no key down, as in hold, the arrows move the note added last.
  `Editor::undo` in an open chord takes back its last step, or the chord with its only note, and leaves the undo stack as it is.
  `ChordCommand` keeps its steps: each note added, with the note on the same string that it replaced, and each move to another string.
  When the chord is finished, the cursor moves past it.
  With a tuplet value, `ChordCommand` starts a `TupletGroup` at the cursor and moves the later events back by its length.
  Inside a group, it fills the empty part at the cursor and moves nothing, and it is not entered without room or with another ratio.
  Then `Entry::refusal` says why, and `Editor` puts it in `notice`.
  `DeleteEventCommand` leaves the place of a note in a group empty, and deletes the group with its last note.
  See `docs/decisions/0027-filling-tuplets.md`.
  `entryAtCursor` gives the length, the shift and the new group of a chord or a rest at the cursor, for both commands.
  `RestCommand` enters a rest as empty time: it shifts the later events back, or leaves a part of a group empty, and adds the measures it reaches past the end.
  `Space` in an open chord finishes it, then enters the rest.
  In a gap, `Editor::deleteBefore` and `deleteAfter` find the rest that the layout draws next to the cursor with `spellVoice`.
  `RemoveTimeCommand` takes its time out and moves the later events forward, with a group that has no notes.
  The cursor stops at these rests too.
  `Editor::tie` makes the chord before the cursor longer with an `ExtendCommand`.
  When `canExtend` says the chord before and the cursor are on both sides of the edge of a tuplet, it enters a `ChordCommand` with the same pitches instead, and ties those notes to it.
  In slur, which `Editor::slur` keeps, a `ChordCommand` slurs its chord to the chord before when it is finished.
  It extends the slur that ends there, or starts one.
  A chord with the same pitches makes the chord before longer instead, in the same way as `Tab`.
  These changes are in the undo step of the chord.
  `SystemView` draws a slur in the color of the cursor from the chord before the cursor to the cursor.
  It takes the octave from `Editor::octave`.
  A note key gives the pitch in this octave, and `usualPitch` in `core/PitchSpelling.h` spells it.
- `Editor` keeps an octave for each staff, by the staff ID.
  A staff without one uses the default of its clef.
  `Editor::moveOctave` changes only this octave, and leaves the notes entered.
  See `docs/decisions/0010-octave-per-staff.md` and `docs/decisions/0028-octave-keys.md`.
- `Left` and `Right` move the cursor to the next start or end of an event in its voice, or to a barline in a gap.
  `Ctrl` + `Left` and `Right` move it by measure, to the start of the measure it is in first.
  The cursor does not go past the end of the piece.
  `Controller::moveCursorByScreen` moves it to the measure that `Window::measureNear` finds one window higher or lower, and scrolls by as much as the cursor moved.
  After every key, `Controller` calls `Window::revealCursor`, which scrolls to show the system of the cursor.
  See `docs/decisions/0045-cursor-in-sight.md`.
  Moving the cursor is not a command and cannot be undone.
- `DeleteEventCommand` deletes a note event and moves the later events of the voice forward.
  `Backspace` deletes the event that ends at the cursor, and `Delete` the one that starts there, so nothing happens in a gap of the voice.
  Ties to the deleted event are removed, so that the note before is not tied to the next one by chance.
  A slur that starts or ends on it moves to the next or previous event, or is removed when it would cover one event.
- A note entered by pitch in a part with a tuning gets a tab position.
  `chooseStrings` in `core/StringAssignment.h` tries every way to put a chord on the strings, and takes the cheapest by the cost of `docs/decisions/0051-string-assignment.md`.
  Its weights are constants in `core/StringAssignment.cpp`.
  `ChordCommand` chooses again on every change of the open chord, and keeps the strings of the notes in `fixedNotes`: those entered by fret, tied from the chord before, or moved to a string by hand.
  `NotationCommand` gives strings to the notes of a part when it gives the part a tuning.
  See `docs/decisions/0057-strings-while-entering.md`.
- On a tab row, `Controller` turns `Shift` + `Up` and `Down` into `Editor::moveNoteToString`.
  It moves the note on the string of the cursor, in the open chord or in the chord before the cursor, to the next free string that plays its pitch, and the cursor goes with it.
  In an open chord the note joins `fixedNotes`, and otherwise a `TabPositionCommand` moves it.
  Moves of the same note one after another join one `TabPositionCommand`, as pitch moves do.
- `PitchCommand` changes the pitches of notes with `Document::setPitch`.
  `tabAfterPitchChange` keeps the string of a moved note if the string plays the new pitch, and chooses again otherwise.
  `Editor::movePitch` uses it to move the selected notes, or the chord before the cursor, by a semitone or an octave.
  `spellPitch` in `core/PitchSpelling.h` spells the pitch after a semitone, and an octave keeps the spelling.
  Moves of the same notes one after another, such as from a held arrow key, join one `PitchCommand`, so one undo takes them all back.
  `Editor::respell` uses it too, for `-`, `^` and `0`, with the pitches of `respelledPitch`.
  It changes the notes tied by `Note::tied` together, because such a tie joins notes of the same spelling.
  Changes of spelling join in the same way, but not with moves.
- `Editor::isModified` tells whether the document differs from the last save.
  `Editor::markSaved` keeps the command at the top of the undo stack, and the document is modified while the top is another one.
  So undo back to the place of the save makes it unmodified again.
  A save also ends the joining of pitch moves, so that a move after it is another undo step.
  `Controller::save` finishes the open chord first, then saves, so the file has what the window shows.
- In debug builds, `Ctrl` + `Shift` + `T` changes the notation of the staff of the cursor: standard, both, tab, then standard again.
  It finishes an open chord first, because the open chord must stay the last command on the undo stack.
  `NotationCommand` gives a part without a tuning the guitar preset, and undo takes it back.
  It stands in for the commands to choose the notation and the tuning, which `docs/roadmap.md` plans in step 19.

`Alt` + `Up` and `Down` move the cursor to the row above or below, through the rows of the staves of all parts in score order.
On a tab row, `Controller` turns `Up` and `Down` into moves to the string above or below, instead of moves of the pitch.
`Shift` + `V` moves it around the four voices of the staff.
The cursor keeps its time and voice number.

## Debug output

`util::debugln` prints a line of a category to stderr in debug builds, when the environment variable `KEYSCORE_DEBUG` names it.
`input` traces the key and mouse events that `Window` receives, and the actions that `Controller` finds for keys.
`edit` traces the commands that `Editor` executes, undoes and redoes, and the changes to an open chord, each by its `description`.
`layout` prints the document, the layout plan and the layout and view trees on every layout, and `mnx` the MNX of each file that is read.
See `docs/decisions/0061-debug-output-by-category.md`.

## Errors

Core functions that can fail return `std::expected`.
See `docs/decisions/0003-error-handling.md` for the full policy.
Every example in the MNX repository loads and renders.
Notation that Keyscore does not support is skipped or drawn simply, without a placeholder yet.
`DocumentParser` collects a `ParseWarning` for what it skips or reads as something close, with its kind and the numbers of its part and measure.
`Document::fromFile` returns them with the document as a `ParsedDocument`.
`core/ParseWarning.h` writes the text of each kind in one place.
An error of `DocumentParser` starts with its part and measure, such as `In part 1, measure 2:`.
See `docs/decisions/0064-warnings-when-reading.md`.
`MainCanvas` and `DocumentManager` catch the exceptions at each entry point from Qt and log them with `qCritical`.
A file that does not open leaves the other windows open.
When no file opens at startup, an empty document opens.
The files that do not open, at startup or from another instance, are listed in a message in the last window.
The warnings of the files that open are in the same message, so that windows do not stack messages.
A file opened from a window shows its warnings in its own window.
For one file, the message has a line for each kind of warning, with how many there are and where the first is, and every warning with its place in the details.
For more than one, it has a line for each file, and the details list the warnings under the name of their file.
`MessageWindow.qml` shows a message with details, with the details in a text area that scrolls and can be copied.
`MessageDialog` shows them only in a dialog that Qt draws itself on macOS, so it is kept for messages without details, such as an error of a save.

## Tests

Tests are in `tests/` and use GoogleTest.
`tests/TestSupport.h` creates a `Controller` without a display and compares its drawing with an SVG in `tests/snapshots/`.
`tests/SvgContext` is the `DrawContext` that writes these SVGs.
It writes the final shapes in absolute pixels, so a change in how the views call `DrawContext` does not change a snapshot if the output stays the same.
The tests also write a PNG from `PainterContext` to the build directory, to check by eye.
`tests/PainterContextTest.cpp` checks `PainterContext` by reading pixels.
The numbers may differ by one in their last decimal, because rounding differs between platforms.
See `docs/decisions/0013-svg-snapshots.md` and `docs/decisions/0069-rounding-in-snapshots.md`.

`tests/AppTest.cpp` opens the windows of the app with `DocumentManager` on the offscreen platform, and types keys with `QTest`.
It checks the titles, the dialogs and the windows that the keys of files open and close.
A warning from QML, such as a name that does not resolve, fails the test, because QML reports such mistakes only at run time.

Saving is checked by reading back.
Every MNX example and every document of the snapshot tests is saved and read back.
The saved file must pass the MNX schema, which `test::validateMNX` checks with json-schema-validator, a library that only the tests link.
The document read back must be saved as the same MNX, and must draw the same, unless the editor state or a tuplet over a barline is drawn.
