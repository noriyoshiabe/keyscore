# 0003. Error handling

Status: accepted.
Date: 2026-10-27.

## Context

Errors were handled in several ways.
Some core functions returned `std::expected`, some threw, and some external library exceptions were not caught.
23 of the 54 MNX examples crashed or threw while loading.
An exception that reaches the Qt event loop ends the app and closes every window.

## Decision

- Expected failures return `std::expected<T, std::string>`.
- Unsupported notation is not a failure.
  The loader keeps going, the layout draws a placeholder, and a warning is collected.
- Exceptions mean bugs only.
- Exceptions from external libraries are caught where the library is called and turned into `std::expected`.
- Every Qt entry point catches exceptions, reports them, and keeps the app running.

## Alternatives

- Exceptions everywhere.
  Failure paths would be hidden from function signatures, and every Qt entry point would still need to catch.
- Reject files with any unsupported notation.
  Most real files would not open while the notation coverage is small.

## Consequences

- Files open even when Keyscore cannot draw everything in them.
- Function signatures show which calls can fail.
- `std::expected` adds some boilerplate on call chains.
