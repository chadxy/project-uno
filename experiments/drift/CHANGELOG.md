# Drift changelog

## Unreleased

- Photo import skips unreadable files at the start of a selection. If none open, the previous playlist stays intact.
- Shuffle now checks other entries before giving up. Previously, a broken image could cause Drift to select the cached current image again even when another photo was available.
- If all alternatives in a multi-photo playlist fail, Drift keeps the displayed image, stops rotation and shows a recovery message.

The [playlist regression tests](tests.cpp) cover these cases with corrupt and missing files.

## 0.1.0

Initial portable preview with Simple and Advanced controls, three landscapes, particle effects and local photo playlists.
