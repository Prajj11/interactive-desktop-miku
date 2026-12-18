# Desktop Spider

A lightweight, interactive hanging spider companion for **KDE Plasma 6 on Wayland** (built and tested on **CachyOS**), using native **C++20, Qt 6, and `layer-shell-qt`**.

## Screenshots

![Desktop Spider hanging over wallpaper](assets/preview.jpg)

| Crawling along the top menu bar | Dropping down on its silk thread |
| :---: | :---: |
| ![Crawling along the top menu bar](assets/crawl-bar.jpg) | ![Dropping down on its silk thread](assets/crawl-drop.jpg) |

![System tray Mode menu showing Still, Lazy Crawl, and Follow Cursor](assets/modes-menu.jpg)

## Features

- **Friendly vector spider** — compact charcoal spider with expressive blinking eyes, subtle idle sway, leg flutter when grabbed or tossed, a silk thread with a tiny anchor bead, and a subtle light rim halo so it stays crisp over light wallpapers, dark windows, and colorful areas. Zero external images or network requests.
- **Hanging & toss physics** — launches centered just below the KDE top panel. Drag vertically to change thread length, drag horizontally to slide the top anchor to where you release, and flick to toss it into a bounded swing and settle.
- **Three switchable modes** (radio menu under **Mode** in the tray/right-click menu):
  - **Still** — manual drag, drop, and toss only.
  - **Lazy Crawl** *(default)* — three relaxed autonomous movements: crawling sideways along the underside of the top menu bar, lowering vertically into the upper ~65% of the desktop, and climbing back up its silk thread. Yields immediately whenever you grab, drag, or toss it.
  - **Follow Cursor** — lazily glides on its silk thread toward your mouse pointer at a ~48 px offset with eyes glancing at the cursor. Becomes click-through so it never blocks clicks (switch back via the system tray icon). Uses a temporary KWin D-Bus script (`org.kde.kwin.Scripting`) that is only loaded while this mode is active and cleanly unloaded on mode switch or exit.
- **Native KDE Wayland integration**
  - Frameless, transparent `QRasterWindow` backed by `zwlr_layer_shell_v1` (`LayerTop`).
  - Stays above ordinary windows and yields to fullscreen applications.
  - Click-through everywhere except the spider body (`wl_surface.set_input_region`).
  - Never steals keyboard focus (`KeyboardInteractivityNone`) and creates no taskbar entry.
  - Respects the top panel's exclusive zone without modifying the panel.
- **Multi-display aware** — keeps the spider bounded on its active display, adds a **Move to Display** tray submenu when multiple monitors are connected, and automatically recovers to the primary display if the active monitor is disconnected.
- **Optional KDE top-panel toggle widget** — compact Plasma 6 applet (`com.local.desktopspider`) that shows on/off status (dimmed when off, crimson border + dot when on) and toggles the spider with one click.

## Dependencies

On Arch / CachyOS with KDE Plasma 6, these are typically already installed:

- `qt6-base` (tested with `6.12.1`)
- `layer-shell-qt` (tested with `6.8.4`)
- `gcc` (tested with `16.2.1`) and `make`
- `kwin` / `plasma-workspace` (tested with `6.8.4`) on Wayland
- Optional (for the panel toggle widget): `kpackagetool6`, `qdbus6`, `plasma5support` (`org.kde.plasma.plasma5support`)

## Build & Run

```bash
# Build
qmake6 -o build/Makefile desktop-spider.pro
make -C build -j$(nproc)

# Run manually
./build/desktop-spider
```

CLI options:

```bash
./build/desktop-spider --reset    # Reset to top-center below the panel on launch
./build/desktop-spider --help     # Show CLI options
./build/desktop-spider --version  # Show version
```

## Controls & Exit Paths

- **Left-click and drag** the spider to reposition or toss it.
- **Right-click** the spider or **system tray icon** for:
  - **Reset Position** — returns the spider below the center of the top edge at default hang length.
  - **Mode** — radio menu to switch between **Still**, **Lazy Crawl** *(default)*, and **Follow Cursor**.
  - **Move to Display** — moves between monitors (shown when 2+ displays are connected).
  - **Launch at Login** — toggles `~/.config/autostart/desktop-spider.desktop` (off by default).
  - **Quit** — exits cleanly.
- **Left-click** the tray icon to reset the spider's position.
- Responds cleanly to `SIGINT` (`Ctrl+C`) and `SIGTERM`.

## Optional: KDE Plasma 6 Panel Toggle Widget

A lightweight panel toggle button lives in `plasmoid/com.local.desktopspider/` and uses `scripts/toggle-spider.sh`.

1. Symlink the toggle script into `~/.local/bin/` (it resolves the repo path automatically via `readlink -f`):
   ```bash
   chmod +x scripts/toggle-spider.sh
   mkdir -p ~/.local/bin
   ln -sf "$(pwd)/scripts/toggle-spider.sh" ~/.local/bin/desktop-spider-toggle
   ```
2. Install (or upgrade after edits):
   ```bash
   kpackagetool6 --type Plasma/Applet --install plasmoid/com.local.desktopspider
   # After editing the widget:
   kpackagetool6 --type Plasma/Applet --upgrade plasmoid/com.local.desktopspider
   systemctl --user restart plasma-plasmashell.service
   ```
3. Add **Desktop Spider Toggle** to your top panel via Plasma's *Edit Mode → Add Widgets* (place it beside the Start button or anywhere you prefer).

### Toggle Script

```bash
./scripts/toggle-spider.sh toggle   # or: on | off | status | reset
```

### Start at Login via the Toggle Script

To start the spider automatically at login (using `flock` to avoid duplicates), create `~/.config/autostart/desktop-spider.desktop`:

```ini
[Desktop Entry]
Type=Application
Name=Desktop Spider
Comment=Start the interactive hanging spider companion at login
Exec=/path/to/repo/scripts/toggle-spider.sh on
Terminal=false
X-KDE-autostart-phase=2
StartupNotify=false
```

Alternatively, toggle **Launch at Login** directly from the system tray menu.

## Configuration

Per-user settings are stored in standard XDG locations:

- Position & preferred display: `~/.config/desktop-spider/settings.ini`
- Autostart entry (optional): `~/.config/autostart/desktop-spider.desktop`

## Known KDE Plasma Wayland Limitations

- **Per-display layer surface** — `zwlr_layer_shell_v1` attaches a surface to one `wl_output` at a time. Dragging and tossing are bounded to the active display; use the **Move to Display** tray submenu to switch displays. Disconnecting the active monitor automatically moves the spider back to the primary screen.
- **Stacking & fullscreen apps** — `LayerTop` keeps the spider above ordinary windows while letting fullscreen apps cover it. KWin ultimately controls compositor stacking (lock screens and system overlays remain above it).
- **Non-Wayland fallback** — on X11 or Wayland compositors without `zwlr_layer_shell_v1`, the app falls back to a frameless `WindowStaysOnTopHint | Tool | WindowDoesNotAcceptFocus` window, where exact placement and taskbar hiding depend on the window manager.
- **Top panel margin** — with `exclusive_zone = 0` and all four anchors set, KWin positions the surface in the usable region below the top panel (`1920×1040` on a `1920×1080` display with a `40 px` panel). Auto-hide or floating panel rules are controlled by Plasma.
- **Global cursor tracking (`Follow Cursor` mode)** — Wayland prevents ordinary apps from reading the global cursor position over other windows. On KDE Plasma, `Follow Cursor` loads a temporary KWin script over D-Bus (`org.kde.kwin.Scripting`) only while that mode is active, and unloads it cleanly on mode switch or exit. On non-KWin compositors, `Follow Cursor` will remain inert while `Still` and `Lazy Crawl` continue to work normally.

## Project Structure & Extension Points

```text
.gitignore
desktop-spider.pro          # qmake6 project file
assets/
  desktop-spider.svg          # Standalone local vector icon
  preview.jpg                 # Desktop preview screenshot
  crawl-bar.jpg               # Crawling along the top panel
  crawl-drop.jpg              # Lowering down on its silk thread
  modes-menu.jpg              # Tray menu showing Still, Lazy Crawl, and Follow Cursor
scripts/
  toggle-spider.sh            # Start/stop/status/reset helper with flock guard
plasmoid/
  com.local.desktopspider/    # Optional KDE Plasma 6 panel toggle widget
src/
  capability.h                # Extension interface for future capabilities
  crawl_capability.{h,cpp}    # Lazy 3-movement autonomous crawl (bar, up, down)
  follow_cursor_capability.{h,cpp} # Smooth offset cursor-follow behavior
  cursor_tracker.{h,cpp}      # KWin 6 D-Bus global cursor bridge (Follow mode only)
  physics.{h,cpp}             # Standalone simulation (drag, anchor glide, toss, bounds)
  spider_renderer.{h,cpp}   # Pure QPainter vector art (spider, thread, tray icon)
  spider_window.{h,cpp}     # Layer-shell window, input mask, screen recovery
  tray_controller.{h,cpp}   # System tray icon and context menu
  settings.{h,cpp}          # QSettings persistence and autostart helper
  main.cpp                  # Entry point, CLI flags, POSIX signal handling
```

To add new capabilities without rewriting rendering, physics, or Wayland window code:

1. Subclass `Spider::Capability` in `src/capability.h` and override any needed hooks:
   - `onTick(dtSeconds, physics)`
   - `onDragStarted(physics)` / `onReleased(physics, velX, velY)`
   - `onPaintOverlay(painter, physics)`
2. Register it with `window.addCapability(std::make_unique<MyCapability>())` in `src/main.cpp`.
3. Add any new preferences to `Spider::AppSettings` (`src/settings.{h,cpp}`).
