# 0065. Keep the attributes and the hard links of a saved file

Status: accepted.
Date: 2026-12-12.

## Context

A save writes a new file next to the target and renames it over the target, with the permissions of the old file (`0041`).
The new file lost the owner, the ACLs and the extended attributes of the old one, such as the tags of the macOS Finder.
A hard link to the old file kept the old content, so the score and its other name drifted apart.

## Decision

- On macOS, the new file takes the ACLs and the extended attributes of the old one with `copyfile`, before the rename.
- It takes the group and the owner of the old one with `chown`, each on its own.
  Only root can give a file to another user, so the owner stays only when the user who saves owns the file or is root.
  A failure of any of these does not stop the save.
- A file with more than one hard link is written in place, as GLib and Vim do.
  Every name of the file then has the new content, and the file keeps everything but its content.
- Linux and Windows keep only the permissions for now.
  They wait for the checks on those systems, which `docs/roadmap.md` lists under "Later".

## Alternatives

- Write every file in place.
  It keeps everything, but a failed write can leave neither the old content nor the new.
  The rename keeps that risk to files with hard links, which are rare.
- Write in place after a backup copy, as Vim can.
  It leaves a second file next to the score on every save, and needs a way to tell the user about it after a failure.
- Use `COPYFILE_STAT` or `COPYFILE_METADATA`.
  They also copy the times of the old file, so a saved file would not look changed.

## Consequences

- Tags, ACLs and other attributes stay over saves on macOS.
- A score with hard links has the new content under every name.
- A failed write to a file with hard links can leave the file broken.
- Linux needs its own calls for the owner, the ACLs and the extended attributes, and Windows `ReplaceFileW`, before a release.
