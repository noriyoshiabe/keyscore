# 0046. Open windows where the last one was

Status: accepted.
The names of the settings are partly superseded by 0047.
Date: 2026-12-02.

## Context

Since `0043`, the pages fill the width of the window, so the size of the window sets the size of the notes.
Every window opened at the size in `DocumentWindow.qml`, so the user had to size it again on every start.
macOS keeps the frame of a window with `NSWindow.frameAutosaveName`, but Qt does not wrap it, and `QWidget::saveGeometry` is not there for the windows of Qt Quick.

## Decision

- `DocumentManager` keeps the place and the size of the last window that opened, moved or was resized, in `QSettings`.
  The settings are under the organization and the application name `Keyscore`.
- The first window opens there.
  Each next window opens a little below and right of the last window, at its size, as macOS cascades windows.
- A window that would be off the screens, as after an external display was disconnected, moves onto a screen, and gets smaller if it must.
- A maximized, full screen or minimized window does not change what is kept.
- A window that takes the place of an untitled window, as `0038` describes, takes its place and size.
- Scripted runs and the tests neither read nor write the settings, so their windows have the same size everywhere.

## Alternatives

- Call `NSWindow.frameAutosaveName` through the native window.
  It works only on macOS, and Qt sets the geometry of the window too.
- Keep only the size, and leave the place to the system.
  The window would open in another place than where the user put it.
- Open each next window on top of the last.
  The new window would hide the old one exactly, and look like the same window.

## Consequences

- The size of the notes stays from one start to the next.
- After many windows, the next start opens where the last of them was, a little below the first.
- The open windows and their files are not restored yet.
