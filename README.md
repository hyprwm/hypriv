## hypriv

A simple image viewer for Wayland compositors written in hyprtoolkit

## Usage

```sh
hypriv image.png
```

- Scroll to zoom, drag to move around
- `+` / `-` zoom, `0` fits the image, `1` shows it at 100%
- Double click switches between fitting and 100%
- The arrow keys move around
- `←` / `→` while it fits, `PgUp` / `PgDn` or the arrows on the edges go through the images in the folder, oldest first
- `i` or the button in the status bar shows everything about the image, EXIF, IPTC and XMP included
- `q` / `Esc` quits

See `--help` for more.

## Build

```sh
cmake -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE:STRING=Release -S . -B build
cmake --build build -j$(nproc)
```

Dependencies:
- hyprtoolkit
- hyprutils
- cairo
- exiv2
- xkbcommon
