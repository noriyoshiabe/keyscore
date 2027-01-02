# Keyscore

Keyscore is a music notation editor that you drive with the keyboard.
It reads and writes [MNX](https://w3c.github.io/mnx/docs/), the W3C JSON format for music notation.
It draws music with the [SMuFL](https://www.smufl.org/) font Bravura, and text with the font Edwin.

The project is at an early stage.
Many notations are not supported yet.

Keyscore will be released under the GPL.
Target platforms are macOS, Windows and Linux.

## Requirements

- A C++23 compiler: Apple Clang, GCC 14 or later, Clang 19 or later, or MSVC.
- CMake 3.21 or later.
- Qt 6.7 or later, for the app.
  The core library and the tests build with Qt 6.4 or later.
- FreeType.
- clang-format 18 or later, to format code.
- Network access at the first configure.
  CMake downloads Bravura, Edwin, the MNX schema and examples, nlohmann/json, json-schema-validator and GoogleTest.

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

CMake options:

| Option | Default | Meaning |
| --- | --- | --- |
| `KEYSCORE_BUILD_APP` | `ON` | Build the Qt Quick app. Turn it off to build only the core and tests. |
| `KEYSCORE_BUILD_TESTS` | `ON` | Build the tests. |
| `KEYSCORE_WARNINGS_AS_ERRORS` | `OFF` | Treat compiler warnings in Keyscore code as errors. |

The build copies the fonts into a `resources` folder next to each binary.

## Run

```sh
./build/keyscore [file.json ...]
```

Each file opens in its own window.
If Keyscore is already running, the files open in the running instance.
With no file, it opens an empty document.
A file that does not open is reported in a message.

To see what the app shows without a window on the screen, type keys and save the window as an image:

```sh
./build/keyscore --keys "8 Enter A S D > A" --grab out.png [file.json ...]
```

Keys are separated by spaces, and written as Qt writes them, such as `A`, `Enter`, `Space` or `Ctrl+S`.
They are the keys of a US keyboard, so `A` types a C.
With these options, Keyscore runs on its own next to a running instance, and quits after the image.
Messages, such as the warnings of a file, are printed to stderr instead of shown.

A debug build prints a trace to stderr when `KEYSCORE_DEBUG` names its categories, separated by commas: `input` for keys and actions, `edit` for the edits, `layout` for the layout trees, `mnx` for the files read, or `all`.

```sh
KEYSCORE_DEBUG=input,edit ./build/keyscore --keys "8 A S D" --grab out.png
```

Current keys:

| Key | Action |
| --- | --- |
| `A` `S` `D` `F` `G` `H` `J` `K` `L` `;` `'` | Enter a note at the cursor: the white keys of a piano, from C in the octave of the staff. The keys are at these places of a US keyboard, so `'` is the key labeled `:` on a JIS keyboard. |
| `W` `E` `T` `Y` `U` `O` `P` | Enter a note of the black keys above them. The key signature and the accidentals before it in the measure choose between a sharp and a flat. |
| Note keys held together | Enter a chord. It is finished when all of the keys are up. |
| `Space` | Enter a rest. In a chord, finish it first. |
| `Tab` | Enter the chord before the cursor again, tied to it, with the current note value |
| `Shift+S` | Turn slur on or off. In slur, each new chord is slurred to the one before, or tied when it has the same pitches. |
| `Shift+H` | Turn hold on or off. In hold, a chord stays open when its keys are up. |
| `Enter` / `Esc` | In hold, finish / cancel the open chord |
| `<` / `>` | Move the octave that the next notes are entered in down / up |
| `Up` / `Down` | Move the selected notes, or the note before the cursor, by a semitone |
| `Ctrl+Up` / `Ctrl+Down` | Move the selected notes, or the note before the cursor, by an octave |
| `1` `2` `4` `8` `1 6` `3 2` `6 4` `1 2 8` | Type a note value: whole to 128th. Dots follow, as in `4 .` for a dotted quarter, and then `/` and a tuplet number, as in `8 / 3` for an eighth triplet. A note key or `Enter` confirms it. `Q` before the digits does the same on every row, and is needed on a tab row. |
| `-` / `^` / `0` | Write the selected notes, or the note before the cursor, with the next letter name above / below, such as C sharp as D flat, or in the usual way again. `^` is `=` on a US keyboard, and `0` is a fret on a tab row. |
| `Backspace` / `Delete` | Delete the chord or rest before / after the cursor. While typing a note value, `Backspace` removes the last key. |
| `Esc` | Cancel the note value being typed, or the chord in hold, or else clear the selection |
| `Left` / `Right` | Move the cursor to the previous / next event boundary in the voice |
| `Ctrl+Left` / `Ctrl+Right` | Move the cursor to the start of the measure / of the next measure |
| `Page Up` / `Page Down` | Move the cursor a window up / down, to the start of a measure |
| `Ctrl+Home` / `Ctrl+End` | Move the cursor to the start / end of the piece |
| `Alt+Up` / `Alt+Down` | Move the cursor to the row above / below. A staff with a five-line staff and a tab staff has two rows. |
| `Shift+V` | Move the cursor to the next voice of the staff |
| `Up` / `Down` on a tab row | Move the cursor to the string above / below |
| `Shift+Up` / `Shift+Down` on a tab row | Move the note on the string of the cursor to the string above / below that plays it |
| `0` to `9` on a tab row | Enter a fret on the string of the cursor. `1` and `2` wait for a second digit, for 10 to 24. In hold, the frets make a chord. |
| `Shift+M` | Type a time signature, such as `3 / 4`, then `Enter`. It goes to the start of the measure of the cursor. |
| `Shift+K` | Type a key signature by its major key, such as `- E` for E flat major, then `Enter`. It goes to the start of the measure of the cursor. |
| `Shift+C` | Type a clef, `G`, `F`, `C` or `P` with the line as a digit if needed, then `Enter`. It goes to the cursor. |
| `Shift+B` | Type a barline, `R` regular, `D` double or `F` final, then `Enter`. It is the first one at the cursor or after it. |
| `Shift+P` / `Shift+O` | Type an instrument to add a part below / above the part of the cursor, then `Enter`: `G` guitar, `G D` guitar in drop D, `B` bass, `B 5` bass with 5 strings, `V` vocals or `K` keyboard. |
| `Shift+I` | Type an instrument, as above, to change the part of the cursor to it, with its tuning. |
| `Shift+N` | Type the notation of the staff of the cursor, then `Enter`: `S` five-line staff, `T` tab staff or `B` both. |
| `Alt+Shift+Up` / `Alt+Shift+Down` | Move the part of the cursor up / down |
| `Alt+Shift+Backspace` / `Alt+Shift+Delete` | Remove the part of the cursor |
| `Ctrl+Z` | Undo |
| `Ctrl+Shift+Z` | Redo |
| `Ctrl+N` | New document, in a new window |
| `Ctrl+O` | Open a file |
| `Ctrl+S` / `Ctrl+Shift+S` | Save / Save as |
| `Ctrl+W` | Close the window |

`Ctrl` is the Command key and `Alt` is the Option key on macOS.

## Test

```sh
ctest --test-dir build -j 10
```

The tests run in a few seconds and need no display.
They include:

- Unit tests for core types such as `Fraction` and `TimeTable`.
- A load-and-render test for every example in the MNX repository.
- SVG snapshot tests in `tests/snapshots/`.
- Pixel checks of `PainterContext`.
- Tests of the app windows on the offscreen platform, built with the app.

Each snapshot test writes a PNG of the drawing to `build/tests/snapshot-output/`, to check by eye.
These images are not committed.
When a snapshot test fails, the actual SVG is written next to the PNG, and the test prints the first different line.
If the change is intended, update the snapshots and check the new images and the diff of the SVGs:

```sh
KEYSCORE_UPDATE_SNAPSHOTS=1 ctest --test-dir build -j 10
```

## Documents

- [docs/design.md](docs/design.md): the current design.
- [docs/roadmap.md](docs/roadmap.md): planned work.
- [docs/coding-rules.md](docs/coding-rules.md) and [docs/writing-rules.md](docs/writing-rules.md): project rules.
- [docs/decisions/](docs/decisions/): design decision records.
