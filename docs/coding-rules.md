# Coding rules

## Language and build

- Use C++23.
  Prefer the standard library: `std::expected`, `std::format`, `std::ranges`.
- Keyscore must build with Apple Clang, GCC 14, Clang 19 and MSVC.
  Clang 18 is not supported: it cannot use `std::expected` with libstdc++, and it rejects valid `std::format_string` calls with libc++.
  Do not use a C++23 feature that one of them lacks.
  Check the compiler support table on cppreference when unsure.
  For example, GCC 14 cannot `std::format` a `std::vector`.
- Who checks which compiler:
  - The maintainer builds on Linux with GCC or on macOS with Apple Clang, whichever is in use at the time.
  - AI agents in the cloud build and test with GCC 14 and Clang 19.
  - MSVC is checked with a GitHub Actions Windows build before each release, not on every commit.
- The app needs Qt 6.7 or later.
- Keyscore code builds with no warnings.
  `cmake/Warnings.cmake` enables them for each Keyscore target: `-Wall -Wextra` on GCC and Clang, `/W4` on MSVC.
  Unused parameters are not reported.
  Warnings in the third-party code fetched by CMake are not ours to fix.

## Layers

- `core/` does not depend on Qt.
  Do not include Qt headers or use Qt types there.
- The Qt layer in the root folder only connects Qt to the core.
  Drawing goes through `DrawContext`.
  Input goes through `qtconv` to core types.
- File paths in `core/` are `std::filesystem::path`, not `std::string`.
  On Windows, a narrow string path takes the code page of the system, which may not hold every character of a file name.
  Convert a `QString` with `qtconv::path`, which goes through UTF-16.
  Write a path in a message with `util::utf8`.
- Open files with the standard library or Qt, which take a `std::filesystem::path` or a `QString`.
  A library that takes a `const char *` path, such as FreeType, gets the content of the file instead.

## Format

- `.clang-format` defines the format.
  Run `clang-format -i` on every file you change.
  Do not format by hand against it.
- The brace style is Stroustrup.
  Function bodies open `{` on a new line, in and out of a class.
  Other blocks open `{` on the same line.
  `else` and `catch` start a new line.
- Braced init lists have no inner spaces: `{0, 0}`.
- clangd (`MissingIncludes: Strict`) checks that includes are complete.
  `tools/clangd-diagnostics.py` prints its diagnostics without an editor.
  clang-format sorts them.

## Names

- Types: `PascalCase`.
- Functions, variables and members: `camelCase`.
  Members have no prefix.
- Enum values:
  - Enums that come from MNX use the MNX spelling, for example `NoteValueBase::quarter`.
    Prefix `_` when the spelling is a keyword, for example `_double`.
  - Other enums use `PascalCase`.
- The `util` namespace uses `snake_case`, like the standard library.
- Constants: `constexpr` and `PascalCase`.

## Errors

- Expected failures return `std::expected<T, std::string>`.
  Examples: a missing file, a broken MNX file, a value out of range.
  All public core APIs that can fail use this form.
- Unsupported notation is not a failure.
  Draw a placeholder, keep loading, and collect a warning.
- Exceptions mean a bug: a broken invariant.
- A `switch` that handles every value of an enum has no `default`.
  The compiler then warns when a new value is not handled.
  Throw after the `switch`, for a value outside the enum.
  A `switch` that handles only some values, such as the glyphs implemented so far, uses `default`.
- Catch exceptions from external libraries, such as nlohmann/json, in the function that calls the library, and return `std::expected`.
- Never let an exception reach the Qt event loop.
  Catch at every Qt entry point (open file, draw, key input), show or log the error, and keep the app running.
  One failing window must not close the others.

See `docs/decisions/0003-error-handling.md`.

## Ownership

- Share with `std::shared_ptr`.
  Point to a parent with `std::weak_ptr`.
- Readers such as layouts and views hold `std::shared_ptr<const T>`.
- Only the `Document` mutation API changes a document.
  It sets parent pointers, updates indexes and records the `ChangeSet`.
  Commands and the parser use it too.
- Check types with `util::typecast`: `is<T>()`, `as<T>()` and `cast<T>()`.
  `is<T>()` matches the exact type only, not derived types.
  So keep inheritance shallow: an abstract base and concrete classes.

## Design

- Write plain object-oriented code.
  A class is a thing in the score or a step of processing.
  Its name tells its role.
- Add abstractions and SOLID-style structure only when one of these actually happens:
  - A second implementation is needed, like the Qt and test versions of `DrawContext`.
  - A test needs a seam to replace a part.
  - The same kind of change keeps touching the same set of places.
    For example, a new element needed four visitor changes, so visitors became virtual methods.
- Do not add an interface with one implementation, dependency injection "just in case", or unused extension points.
- Keep inheritance shallow.
  Hold data as value types, like `Fraction`, `Point` and `Pitch`.
  Use sharing and mutable state only where needed.
- Put functions and types that only one `.cpp` file uses in an unnamed namespace, not `static`.
  `static` cannot apply to a type, so one form covers both.

## Text for debugging

- A value or a tree of plain data, such as `Fraction`, `Pitch`, `Document` and `LayoutPlan`, has a `std::formatter`.
  It derives from `util::plain_formatter` and defines only `format`.
  So `std::format` and `util::debugln` take it with `{}`.
- A class with virtual methods, such as `Command`, `Event`, `Layout` and `View`, has `description()`.
  A `std::formatter` cannot choose the text by the type of the object at run time.
- `MNX::dump` is not text for debugging.
  It writes the MNX JSON, which saving uses, and the `mnx` category of the debug output prints it.

## Numbers and units

- Musical time is always a `Fraction`, where a whole note is 1.
  Never use floating point for musical time.
- Layout coordinates are in staff spaces, with y pointing up.
  One staff space is 1/4 of the SMuFL em.
  Only `Window` converts to pixels.

## Comments

- Do not comment what names, signatures or a short read of the code already tell.
- Do not repeat what `docs/design.md` or a decision record says.
  The same fact in two places drifts apart.
- Comment what a signature cannot show.
  For example: whether a range includes its ends, what an empty value means, or a call that must follow, such as `notify` after changes.
- Comment a deliberate choice that a simpler rewrite would break.
  Also give background that a reader cannot get from the code.
- For math, write the formula and how it is derived.
- When code only makes sense with the MNX or SMuFL spec, quote the spec and give the URL or section.
- Reference a decision record only where a reader would otherwise want to "fix" a deliberate design.
  Give its path, for example `docs/decisions/0001-time-based-voice-storage.md`.
- When unsure whether a comment helps, leave it out.
- Write comments and commit messages in English.

## Markers

| Marker | Meaning | Who writes it |
| --- | --- | --- |
| `// TODO: ...` | A missing feature or later work. | Anyone. |
| `// PROVISIONAL: ...` | Works, but is simplified on purpose. Say what is left out and what the real version should do. | The maintainer. AI agents only when asked. |
| `// FIXME: ...` | A known bug. | Anyone. |

`grep -rn "PROVISIONAL:"` lists all provisional code.

## Tests

- Add tests for core changes.
- The tests must stay fast enough to run before every commit.
  `ctest -j 10` should finish in a few seconds.
  No test waits for time to pass or uses the network.
- Check rendering changes with SVG snapshots.
  Update a snapshot only when the new output is intended, and look at the PNG in `build/tests/snapshot-output/` first.
- Tests pass before every commit.
