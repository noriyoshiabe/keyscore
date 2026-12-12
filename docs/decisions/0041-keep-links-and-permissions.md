# 0041. Keep the link and the permissions of a saved file

Status: accepted.
Superseded in part by `0065`: the owner, ACLs, extended attributes and hard links are kept now.
Date: 2026-12-02.

## Context

A save writes a new file next to the target and renames it over the target (`0038`).
The new file had the default permissions, and a link at the path was replaced by a file.
A user who keeps scores behind a link, or with permissions of their own, would lose them on every save.

## Decision

- A save follows the links of the path, and writes next to the file that they point to.
  The link stays, and points to the new file.
- The new file takes the permissions of the old one before the rename.
  A failure to set them does not stop the save.
- The owner, ACLs, extended attributes such as the tags of the macOS Finder, and hard links are not kept.

## Alternatives

- Write the file in place.
  Everything about the file would stay, but a failed save could leave neither the old content nor the new.
- Copy the owner, ACLs and extended attributes too.
  Each system needs its own API, and the standard library has none for them.

## Consequences

- Links and permissions stay over saves.
- A hard link to the file keeps the old content after a save.
