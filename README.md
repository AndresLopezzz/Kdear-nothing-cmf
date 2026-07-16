# kdear

A KDE Plasma 6 widget to control Nothing / CMF earbuds (battery, noise
cancellation, EQ, bass) over Bluetooth — no phone app needed.

Inspired by the [Nothing X](https://nothing.tech) mobile app; protocol derived
from the [ear-web](https://github.com/radiance-project/ear-web) reference.

![screenshot](docs/screenshot.png)

## Features

- Live battery for left / right / case
- Noise cancellation: On (with Low / Mid / Strong / Adaptive), Transparency, Off
- Equaliser presets (Original, Bass Boost, Treble, Balanced, Vocal, Classical)
- Bass enhancement with a level slider
- Lives in the system tray; Plasma positions and dismisses the popup natively
- Nothing-X-style dark UI

## Supported models

The wire protocol is shared across the Nothing / CMF lineup, so kdear works with
many models. Feature availability is gated per model in
[`src/bluetooth/models.h`](src/bluetooth/models.h).

| Model | Status |
|-------|--------|
| CMF Buds 2 Pro | ✅ tested |
| CMF Buds 2a | ✅ tested |
| CMF Buds / Buds Pro, Nothing Ear / Ear (2) / Ear (a) | ⚠️ profile present, untested |

Unrecognised devices fall back to the full CMF Buds 2 Pro feature set.

## Requirements

- KDE Plasma 6 (Wayland or X11)
- Qt 6 (Core, Qml, Bluetooth), CMake ≥ 3.16, a C++17 compiler
- `kpackagetool6` (ships with Plasma)
- Earbuds already paired in your system Bluetooth

## Install

```bash
git clone <repo-url> kdear && cd kdear
./install.sh
```

Then reload Plasma so the widget appears:

```bash
kquitapp6 plasmashell && kstart plasmashell
```

Add it: right-click your panel or system tray → **Add Widgets** → search
**kdear**. Open the popup, scan for your paired earbuds, and connect.

`install.sh` builds the `com.kdear` QML plugin (the in-process Bluetooth
backend) and installs the Plasma widget, all under `~/.local` — no root needed.

## Uninstall

```bash
kpackagetool6 --type Plasma/Applet --remove com.github.kdear
rm -rf ~/.local/lib/qt6/qml/com/kdear
```

## Troubleshooting

- **Widget is blank / "module com.kdear is not installed"** — the QML plugin
  isn't on Qt's import path. Confirm `~/.local/lib/qt6/qml/com/kdear/` exists
  after `./install.sh`. On KDE Plasma this path is scanned by default; if your
  distro uses a different user QML dir, either export
  `QML_IMPORT_PATH=$HOME/.local/lib/qt6/qml` for the Plasma session, or install
  system-wide: `cmake -B build -S . && sudo cmake --install build` (installs to
  `/usr/lib/qt6/qml`).
- **Changes don't show after reinstalling** — the plugin is loaded into
  plasmashell; fully restart it: `kquitapp6 plasmashell && kstart plasmashell`.
- **Scan finds nothing** — pair the earbuds in your system Bluetooth settings
  first, and make sure `bluetoothctl devices` lists them.
- **A control is missing for your model** — features are gated per model in
  `src/bluetooth/models.h`; unknown devices get the full CMF Buds Pro 2 set.

## How it works

kdear is a Plasma applet (`plasmoid/`) written in QML. Its Bluetooth logic is a
C++ QML plugin (`src/`, module `com.kdear`) that runs in-process inside
plasmashell and exposes a `KdearState` singleton to the UI. Because it is a real
plasmoid, Plasma handles tray positioning, focus-out dismissal, and the single
tray icon — things a standalone app can't do on Wayland.

```
plasmoid/contents/ui/   QML UI (main.qml, Full.qml) + assets
src/bluetooth/          protocol codec, device I/O, model registry
src/state.*             KdearState: properties + commands exposed to QML
src/plugin.cpp          registers the com.kdear QML module
```

## Adding a model

Add a row to `modelRegistry()` in `src/bluetooth/models.h` with the model's
display name, a `nameMatch` substring (matched against the Bluetooth device
name), and its feature flags (ANC / strength ladder / EQ presets / enhanced
bass). Rebuild with `./install.sh`. Contributions welcome.

## A note on images

The earbud renders in `plasmoid/contents/assets/` are the manufacturer's
product images, reused from ear-web for a familiar look. They are **not** part
of the GPL-licensed code and remain the property of their owner. If you
redistribute kdear, consider replacing them with your own artwork.

## Credits

- Protocol reverse-engineering: [ear-web](https://github.com/radiance-project/ear-web)
- UI inspiration: Nothing X

## License

[GPL-3.0](LICENSE). Not affiliated with or endorsed by Nothing Technology Ltd.
