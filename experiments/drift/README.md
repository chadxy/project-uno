# Drift 0.1.1

A small offline wallpaper studio for Project Uno. Choose an illustrated landscape or your own photos, preview motion, then apply a still or start a live layer. Drift uses no account, network service or background installer.

![Simple controls and the Amber Lake scene](simple.png)

See the [changelog](CHANGELOG.md) for playlist and live wallpaper recovery fixes.

## Run the portable build

Extract the archive first. The executable is at the top level of the extracted folder. Both packages target **64-bit x86**.

- **Windows** — Open `Drift.exe`. The executable is unsigned. It targets Windows 7 SP1 through 11 and includes the MinGW runtime. Verify the checksum before use.
- **Linux** — Run `./drift` in the extracted directory. If necessary, run `chmod +x drift`. The build targets glibc 2.31 or newer, including current Ubuntu, Mint, Debian and Fedora installations with X11 or XWayland, Fontconfig, Xft, Xrender, Xext, Xinerama, Xcursor and Xfixes. No FLTK installation is required.

## Choose your wallpaper

1. Pick one of the three scenes, or use **+ Photos** to select up to 100 local JPEG, PNG or BMP files. Ctrl-click to select several. A new selection replaces the playlist. Selecting a landscape switches back to the three built-in scenes.
2. Click **Motion** to cycle through snow, rain, fireflies and no motion. **Rotate** cycles through off, 1, 5, 15 and 60 minutes. **In order** toggles shuffle. **Next** advances immediately.
3. **Set still** applies the base image without particles. Live playback stops only after the wallpaper change succeeds. If Drift reports an error, playback continues and you can retry. The image stays after closing. **Start live** runs the animated layer and rotation while Drift stays open. Minimize the controls to keep it running. **Stop live** removes the layer. Rotation by itself only changes the preview.
4. **Advanced** adds photo crop or letterbox, brightness from 40% to 100%, and motion speed from 1× to 3×. Changes affect the preview and active live layer. Click **Set still** again to update a saved background.

![Advanced controls with the Polar Tide scene](advanced.png)

## Desktop support and limits

| Desktop | Set still | Live layer |
| --- | --- | --- |
| Windows Explorer | Windows wallpaper API | Experimental. Requires Explorer to expose a WorkerW behind the icons. Some Windows 7 and 11 configurations lack this layer. |
| GNOME, Cinnamon, MATE | gsettings | X11 only, desktop shell may obscure it |
| KDE Plasma | plasma-apply-wallpaperimage | X11 only, Plasma may cover it |
| Xfce | xfconf-query updates existing last-image keys on all workspaces and displays | X11 only, xfdesktop may cover it |
| Wayland | Supported desktop helper plus XWayland for the controls | Disabled |

The live layer targets the first screen. On X11 it sits below normal windows and ignores mouse input. If hidden, stop live and use a still. Live frames are capped at roughly 15 fps. High resolutions use more CPU. Choose no motion to avoid continuous repaints. No video playback, automatic startup or saved playlists in this version.

Use trusted photos up to 50 MB, 25 megapixels and 10,000 pixels per side. Loading large photos may briefly pause the controls. No EXIF auto-rotation. Drift opens the first readable photo and keeps the previous playlist if the whole selection fails. Next and timed rotation skip unreadable entries, including in shuffle mode. If every alternative in a multi-photo playlist fails, Drift keeps the current image and turns rotation off. Restore the missing files or choose a new playlist, then select a rotation interval again.

Drift stores up to two BMP snapshots under `%LOCALAPPDATA%\Drift` or `~/.local/share/drift`. They can include personal photos. Use system settings to restore your earlier wallpaper before deleting the snapshots. Closing Drift or pressing Escape ends live playback. If your desktop shell restarts, relaunch Drift.

## Build and test

Use a Linux host with GNU Make, curl, tar, sha256sum, C++17 and FLTK 1.3 development packages. On Debian install `build-essential curl ca-certificates libfltk1.3-dev libx11-dev libxext-dev libxft-dev libxrender-dev libxcursor-dev libxfixes-dev libxinerama-dev libfontconfig-dev`. For Windows cross-compilation add `g++-mingw-w64-x86-64-posix` and use the POSIX threading variant of MinGW. Run from this directory.

```sh
make linux
make test
make windows MINGW=x86_64-w64-mingw32
```

Use the POSIX MinGW gcc and g++ alternatives for the Windows build. Output is in `build/`. The Makefile verifies downloaded source hashes. To exercise live windows in a disposable X display, install xvfb and xauth, then run `DRIFT_TEST_DISPLAY=1 xvfb-run -a build/tests`. Tests cover rendering, bitmap round trips, invalid images, playlist recovery, layout changes, timers and desktop helper failures. They never set your real wallpaper.

The regression suite simulates successful and failed wallpaper changes. Xvfb and Wine can check the GUI, but native Windows 7 SP1 through 11, physical monitors and individual Linux shells still need field tests. See the release notes for the checks performed on this build.

Drift is based in part on the work of the FLTK project. Image decoding uses stb_image in the public domain. See [build instructions and dependency hashes](Makefile) and [regression tests](tests.cpp).
