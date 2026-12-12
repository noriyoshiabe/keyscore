# 0061. Debug output by category, with a trace of the input and the edits

Status: accepted.
Date: 2026-12-12.

## Context

Debug builds printed the document, the layout plan, and the layout and view trees on every layout, and the MNX of every file that was read.
This output was made to check the app by hand.
It grew with the score, and it hid everything else.

`Command::description` and `Event::description` were meant for a trace of what the user did, as `description` is in Apple's Core Foundation.
Nothing printed them, and the descriptions of the commands were written in different forms.
`ChordCommand::description` was marked provisional because it did not say which notes it entered.

## Decision

- `util::debugln` takes a category: `input`, `edit`, `layout` or `mnx`.
- The environment variable `KEYSCORE_DEBUG` names the categories to print, separated by commas, or `all`.
  Without it, nothing is printed.
- `util::debugln` is a macro in debug builds too, so that its arguments are not evaluated when the category is off.
  A tree dump of a large score is costly even when it is not printed.
- `input` prints each key and mouse event as `Window` receives it, and the action that `Controller` finds for a key.
- `edit` prints each command when `Editor` executes, undoes or redoes it, and each change to an open chord or to a command that a move joins.
- Every `description` is one line in the same form: what is done, then where, such as `Chord C4 E4 G4, 1/4, at part 1, staff 1, voice 1, time 3/4`.
  Part, staff and voice are numbered from 1, as the user sees them.

## Alternatives

- Remove `Command::description`, since nothing printed it.
  A trace of the keys and the edits is what is needed to follow a bug found by hand, so the descriptions get a use instead.
- Choose the categories with a key in the app.
  An environment variable is enough for a developer, needs no UI, and works for `--keys` runs.
- Print the default categories without the variable.
  Any default would print something that a given check does not need.

## Consequences

- A check by hand prints only what it needs, such as `KEYSCORE_DEBUG=input,edit`.
- A new command must write a description in the same form.
- Printing the trees only when asked, and keeping them small for large scores, is still left for later.
