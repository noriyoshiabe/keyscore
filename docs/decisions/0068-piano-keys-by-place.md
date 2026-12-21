# 0068. Match the piano keys by their place on the keyboard

Status: accepted.
Date: 2026-12-18.

## Context

`0012` matches keys by the Qt key code, which follows the labels of the keyboard layout.
The piano keyboard of `0066` is a shape, not a set of labels.
On a German keyboard `Y` and `Z` change places, on a French one `A` and `Q` do, and on a JIS keyboard the key right of `;` is labeled `:` instead of `'`.
By key code, the piano keyboard would have holes or keys out of order on those layouts.

## Decision

- The note keys of the piano keyboard are matched by their place on the keyboard.
  The app layer turns the native key code of each system into a place: the virtual key code on macOS, and the scan code on Windows and Linux.
  Qt gives them as `nativeVirtualKey` and `nativeScanCode`.
- The places are named after the keys of a US keyboard, such as `A` and `Semicolon`, and the core works with these names.
- Every other key is still matched by key code and modifiers, as in `0012`.
  So `Ctrl` + `Z`, `Shift` + `H`, the digits, `-`, `^`, `<` and `>` follow the labels.
- A key with `Ctrl` or `Alt` is not a note key, even at the place of one.

## Alternatives

- Match every key by place, as `0012` considered.
  On a French keyboard the key labeled `Z` would not undo, and commands named by their letters would be lost.
- Match the piano keys by key code.
  It needs no code for each system, but works only where the labels are those of a US or JIS keyboard, and the JIS key labeled `:` needs a key code of its own.

## Consequences

- Each system needs a table from its native codes to places, and each is checked on that system before a release.
- Tests in the core use places directly.
  The tests of the app need native codes for the system they run on, or a way to send places.
- The status area and the documents can name the keys as on a US keyboard, and say where the JIS labels differ.
- An input method, such as one for Japanese, must not take the keys of the score, as is needed now.
