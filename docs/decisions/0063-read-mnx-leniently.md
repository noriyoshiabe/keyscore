# 0063. Read MNX without the schema, and validate saved files in the tests

Status: accepted.
Date: 2026-12-12.

## Context

`MNX::load` validated every file against the MNX schema before it read it.
The schema allows no property that it does not know.
So a file with one feature from a newer MNX, or with a property that another program adds, did not open at all, even when Keyscore could read everything else in it.
A content type that Keyscore did not know threw an exception, which nothing caught.

The schema still matters for what Keyscore writes: a saved file must be valid MNX, so that other programs can read it.

## Decision

- `MNX::load` does not validate a file.
  It reads the properties that Keyscore knows and skips the others.
- A value of the wrong type, or a property that is missing, is still an error, because the file cannot be read.
  nlohmann/json is built with `JSON_DIAGNOSTICS`, so its error names the place of the value, such as `/parts/0/measures/2/...`.
- Content of a type that Keyscore does not know is read as `MNX::UnknownContent` and skipped.
  Its time is not known, so it takes none.
- The tests validate every file that Keyscore saves, with `test::validateMNX`.
  json-schema-validator is linked only by the tests, and the app no longer carries the schema.

## Alternatives

- Validate on load, and only warn about what fails.
  The schema reports every property that it does not know, which the user cannot act on.
  What is lost is better told by `DocumentParser`, which knows what it skips.
- Keep the validation, with a schema that allows more.
  It would have to follow every MNX change, and would still reject the files of a newer MNX.

## Consequences

- A file from a newer MNX opens with what Keyscore knows of it.
- What Keyscore skips is not told to the user yet, and is lost on save.
  Warnings for it come next.
- The events after an unknown content type can come earlier than the file means.
