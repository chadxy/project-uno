# Drift changelog

## Unreleased

- **Set still** keeps live playback running if saving the snapshot or applying the wallpaper fails. The controls become available again for a retry.

- Photo import skips unreadable files at the start of a selection. If none open, the previous playlist stays intact.
- Shuffle now checks other entries before giving up. Previously, a broken image could cause Drift to select the cached current image again even when another photo was available.
- If all alternatives in a multi-photo playlist fail, Drift keeps the displayed image, stops rotation and shows a recovery message.

The [regression tests](tests.cpp) cover corrupt and missing files and simulate a failed wallpaper change followed by a successful retry.

## 0.1.0

Initial portable preview with Simple and Advanced controls, three landscapes, particle effects and local photo playlists.
