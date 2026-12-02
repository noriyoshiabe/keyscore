# 0042. Type keys and grab the window from the command line

Status: accepted.
Date: 2026-12-02.

## Context

The tests check the behavior of the app, but nobody sees what it shows until the maintainer runs it by hand.
An agent tried to run the app and stop it after a few seconds.
That was refused, and with reason: stopping it by name would stop a Keyscore that the maintainer is using, and the app takes over the local server of a running instance at startup.

## Decision

- `--keys "<keys>"` types the keys in the window, separated by spaces, such as `"8 Enter C D E Ctrl+S"`.
  A key is written as `QKeySequence` writes it.
- `--grab <image>` saves the window as an image after the keys.
- With either option, the app opens the files, does what the options say, and quits by itself.
  It neither forwards the files to a running instance nor listens for one.
  So it can run next to a Keyscore in use.
- It runs on the offscreen platform, unless `QT_QPA_PLATFORM` names another one.
  Its window does not show on the screen of the maintainer.
- The options are in every build, so a release build can be checked the same way.

## Alternatives

- A permission rule for the agent to run and stop the app as before.
  It would still stop a Keyscore in use, and take over its local server.
- Only the offscreen tests.
  They check what they assert, but do not show the drawing, the status bar or the dialogs.
- Run the app on the real platform and take a screenshot.
  It needs permissions to record the screen and to send keys, and it shows a window to the maintainer.

## Consequences

- An agent can check a change in what the app shows, with a picture.
- Native dialogs, focus and quitting are not seen on the offscreen platform, and are still checked by hand.
- Keys held together, as in a chord, cannot be typed yet.
