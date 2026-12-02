# 0047. Name the app under the domain of the author

Status: accepted.
Date: 2026-12-02.

## Context

`0046` keeps the place of the windows in `QSettings`, under the organization and the application name `Keyscore`.
On macOS, `QSettings` names its file by the organization domain, and without one it makes a domain up from the organization name.
The bundle ID of macOS, and the app IDs of other systems, are names in the same reverse DNS form.
A name of this form should be under a domain that its owner holds, so that it is not the same as the name of another app.
The author makes more apps alone, and a domain for each of them would be more to renew and to keep.

## Decision

- The organization domain is `abechan0212.com`, the domain of the author.
- The organization name is `abechan0212`, the same as the domain.
  So the apps of the author are together where Windows and Linux keep settings, as in `HKCU\Software\abechan0212\Keyscore` and `~/.config/abechan0212/Keyscore.conf`.
- The application name is `Keyscore`, so the settings are in `com.abechan0212.Keyscore.plist` on macOS.
- The bundle ID and other app IDs, when they come, are under the same domain, such as `com.abechan0212.keyscore`.
- The names are written in `main.cpp` for now.
  Later they come from CMake cache variables, with these names as the defaults, so that a fork or a package can give its own.

## Alternatives

- A domain for the product.
  Each app would need a domain of its own, renewed for as long as the app lives.
- A domain that nobody holds, such as the made-up `com.keyscore`.
  Another app could take the same name.
- `io.github.<user>.keyscore`, as Flathub allows.
  It ties the name of the app to where its code is hosted.
- The organization name `Keyscore`, the same as the app.
  The paths would read `Keyscore/Keyscore`, and the next app of the author would be in another place.

## Consequences

- The settings kept before this change are not read, so the window opens at its first size once.
- The domain must be renewed for as long as the app is given out.
- An app that passes to another owner keeps its name under this domain, because a bundle ID cannot change in the App Store.
