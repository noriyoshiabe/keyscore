# Agent guide

Keyscore is a keyboard-first music notation editor in C++23 and Qt 6.
Read these documents before you change code.

- @README.md: what the project is, and how to build and test it.
- @docs/design.md: how the code is structured now.
- @docs/roadmap.md: the planned changes, in order.
- @docs/input.md: the keyboard input.
- @docs/tab.md: tablature.
- @docs/coding-rules.md: rules for code and comments.
- @docs/writing-rules.md: rules for documents and decision records.
- `docs/decisions/`: why things are the way they are. Read the record that matches the area you change.

## How to work

- Build and run the tests before every commit: `cmake --build build && ctest --test-dir build -j 10`.
- Check that the build prints no warnings from Keyscore code.
  Do not filter the build output down to errors only.
- All tests must pass before you commit.
- If a rendering change is intended, update the snapshots with `KEYSCORE_UPDATE_SNAPSHOTS=1`, and look at the new images in `build/tests/snapshot-output/` and the diff of the SVGs before you commit them.
- To check what the app shows, run it with `./build/keyscore --keys "..." --grab <image>` and look at the image.
  It does not touch a Keyscore that the maintainer is running.
  Native dialogs and quitting still need a check by hand.
- Run `clang-format -i` on every file you change.
- Run `tools/clangd-diagnostics.py` on every C++ file you change, and fix what it reports.
  It shows what clangd shows in an editor, such as missing includes, which the build does not report.
- Update the related documents in the same commit as the code.
- When you make a design decision, add a record to `docs/decisions/` in the same commit.
- Do not add `// PROVISIONAL:` markers unless the maintainer asks for them. Use `// TODO:` or `// FIXME:` instead.
- Write code comments and commit messages in English.
