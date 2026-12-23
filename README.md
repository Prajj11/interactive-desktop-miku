# Desktop Miku for Fedora KDE

A small desktop singer adapted from [lazy-desktop-spider](https://github.com/Prajj11/lazy-desktop-spider) at 0b72bb2. It keeps the Qt 6, C++20 and LayerShellQt approach and adapts the original KWin cursor bridge and signal handling. The installer uses the chibi Hatsune Miku strips in assets/Miku for new installations. Existing custom sprites take priority. The built-in vector drawing remains available as a fallback.

## Build and run

On Fedora 45 KDE Plasma Wayland, install the development packages once if needed.

```sh
sudo dnf install gcc-c++ make qt6-qtbase-devel layer-shell-qt-devel pkgconf-pkg-config
./scripts/build.sh
./build/desktop-miku
```

The build script also runs the motion tests and saves a 120 px thumbnail to build/preview.png. This working copy has a local Fedora compiler and development headers under build/sys for use without sudo. A fresh clone uses the system packages above.

For a per-user menu launcher, run `./scripts/install.sh` after building. Open **Desktop Miku** in the KDE application launcher or run `~/.local/bin/desktop-miku`. Only one instance runs at a time. Quit from the tray before restarting after a rebuild. To remove the installed app and its login entry, quit and run `./scripts/install.sh --uninstall`. Preferences and custom images are retained.

## Controls

Press **Meta + Shift + M** to bring Miku above windows or hide her. The shortcut can also launch her when she is closed. Change it under KDE System Settings → Keyboard → Shortcuts → Show or hide Miku.

- Miku stays above application windows while shown. Right-click the singer or tray icon for the interaction menu.
- Click for a smile, double-click to dance, hold to pick up, drag and flick to toss. Gravity returns her to the bottom. Repeated clicks can annoy her.
- **Free Roam** walks and rests. **Stay Here** keeps the current horizontal position. Both fall asleep after about 100 seconds without interaction. Click to wake.
- **Follow Cursor** follows the horizontal pointer position on the selected display. It temporarily loads a KWin script over session D-Bus, removed when leaving the mode or quitting normally. The other modes use local pointer events.
- **Play Mode** introduces a bouncing ball. Click or throw it and the singer chases and kicks it. **Dance Mode** and **Sleep Mode** sustain their respective animations.
- **Settings** controls size, animation speed, movement frequency, throw sensitivity, system beep, display, mode and optional login startup. Choose **Reset preferences** to restore defaults and disable startup.
- Settings live in `~/.config/local/desktop-miku.conf` by default. The last position is saved on normal exit.

## Replacement sprites

Place transparent PNGs you have permission to use under `~/.local/share/local/desktop-miku/sprites/` and restart. Each file is one horizontal strip of equal square frames. For example, a 960 × 120 PNG gives eight 120 px frames at 10 fps at normal speed. One square image also works. Keep feet centered at the bottom. Missing poses use the vector singer.

```text
idle.png  walk.png  run.png  happy.png  wave.png  stretch.png  yawn.png
sit.png   sleep.png dance.png grab.png   air.png   land.png     annoyed.png  curious.png
```

## Verification

The motion tests cover bounds, landing, following a target, chasing a ball, dancing and sleep. To check the compositor, try clicking an icon through a transparent corner, dragging across the panel edge and switching layers. Check fullscreen behavior, scaling and monitor removal on the target display setup. To inspect process memory, run `grep -E '^(Pss|Rss):' /proc/$(pgrep -x desktop-miku)/smaps_rollup`. PSS apportions shared pages across processes.

## Pip artwork

The original Pip sprite pack is in [assets/Pip](assets/Pip/README.txt).
Use the supplied sprites directory in place of your custom sprite folder, then restart the app.
The updated loader mirrors right-facing walk and run strips on leftward movement. The optional
jump.png covers ascent, falling back to air.png when absent. The artwork generator in
scripts/pip.cpp uses Qt 6. Compile with Qt6Gui and Qt6Core and run from the project root to regenerate the strips.
