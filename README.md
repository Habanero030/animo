# Animo

Animo is a small, cozy ambient animation player for your second screen. Put it
on the spare monitor in fullscreen, and a cute pixel-art scene loops while you
work on the other one.

It ships with animated pixel scenes and plays your own animations too: GIFs,
animated PNGs and WebPs, still images, and video loops (MP4, WebM, MKV, MOV).

![Animo playing the campfire scene](docs/screenshot.png)

## Features

- **Built-in pixel scenes** - campfire, night window, and aquarium, drawn as
  hand-made pixel art and bundled into the binary.
- **Your own animations** - add files with the file picker, or drag and drop
  them onto the window. They are copied into a local library and remembered
  between runs.
- **Wide format support** - animated and still images through Qt's image
  plugins, video loops through Qt Multimedia (muted, looping).
- **Made for a second screen** - one key enters fullscreen, the chrome hides
  itself, and the scene fills the screen edge to edge.
- **Crisp pixels** - nearest-neighbour scaling, no blurry upscaling.
- **Follows your desktop** - the Omarchy theme (light or dark), the UI
  language, and the window rounding.
- **Keyboard first** - everything works without a mouse.

## Scenes

![The scenes panel](docs/scenes.png)

The scenes panel (`S`) lists the built-in scenes and everything you added.
Double-click a scene, or press `Enter`, to show it. Your added scenes can be
removed with `Delete`; the built-in ones stay.

## Supported formats

| Kind | Formats |
| --- | --- |
| Animated images | GIF, APNG, animated WebP |
| Still images | PNG, WebP, BMP |
| Video loops | MP4, WebM, MKV, MOV, M4V |

Anything Qt can decode on your system can be added. Videos play muted and loop
forever. Adding a file copies it into `~/.local/share/animo/animations/`
(`%LOCALAPPDATA%\animo\animations` on Windows); the original is never touched.

## Download

Builds for the latest release live on the
[Releases](https://github.com/Habanero030/animo/releases) page:

| Format | Platform | Notes |
| --- | --- | --- |
| `.AppImage` | Linux (any distro) | Portable: `chmod +x` and run it. |
| `.deb` | Debian / Ubuntu | `sudo apt install ./animo_<version>_amd64.deb` |
| `.tar.gz` | Linux | Plain install tree, for other package managers. |
| `.exe` (in a zip) | Windows | Unzip and run `animo.exe`. |

## Install (Arch / Omarchy)

There is no AUR package yet; build it yourself, it takes a minute:

```bash
git clone https://github.com/Habanero030/animo
cd animo
bin/build
cmake --install build --prefix ~/.local
```

That puts the binary, desktop entry, and icon in `~/.local`, so Animo shows up
in your app launcher.

## Build from source

You need a C++17 compiler, CMake 3.21+, and Qt 6 (Core, Gui, Network, Qml,
Quick, QuickControls2, Multimedia, Test; DBus and Svg on Linux).

```bash
bin/build          # configure and build into build/
bin/test           # build, then run the test suite offscreen
./build/animo      # run it
```

On Arch: `sudo pacman -S base-devel cmake qt6-base qt6-declarative qt6-multimedia qt6-svg`.
On Debian/Ubuntu: `sudo apt install build-essential cmake qt6-base-dev qt6-declarative-dev qt6-multimedia-dev libqt6svg6-dev qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-layouts qml6-module-qtmultimedia`.
On Windows, build in an MSYS2 UCRT64 shell with the Qt6 packages installed.

## Packages

The release artifacts are built by GitHub Actions:

- `bin/appimage` builds the AppImage locally with linuxdeploy (downloaded into
  `~/.cache/animo-tools` the first time).
- `cpack` in `build/` makes the `.deb` and `.tar.gz` (the `windows` job in
  `.github/workflows/release.yml` makes the Windows zip).

## Keyboard shortcuts

| Key | Action |
| --- | --- |
| `Space` | Play / pause |
| `Left` / `Right` | Previous / next scene |
| `F` / `F11` | Toggle fullscreen |
| `A` / `Ctrl+O` | Add animations |
| `S` | Show / hide the scene list |
| `M` | Cycle fill / fit / stretch |
| `+` / `-` / `0` | Speed up / slow down / reset speed |
| `Delete` | Remove the selected added scene |
| `?` / `F1` | Show the shortcuts |
| `Q` / `Ctrl+Q` | Quit |
| `Esc` | Close a panel, or leave fullscreen |

## Development

- `src/backend.{h,cpp}` - the scene library and playback state exposed to QML.
- `src/Main.qml` - the window, the scene stage, and the panels.
- `src/theme.{h,cpp}` - follows the Omarchy palette live.
- `src/translator.{h,cpp}` - follows the Omarchy language; catalogs are in
  `src/i18n/`.
- `src/portalfilepicker.{h,cpp}` - the native file dialog over D-Bus.
- `tests/animo_tests.cpp` - backend, theme, translation, catalog, and window tests.

## Credits

- Pixel scenes are generated programmatically and bundled with the app.
- The pixel font is [VT323](https://fonts.google.com/specimen/VT323) (SIL OFL).
- Starter structure comes from the Omarchy app templates by
  [David Heinemeier Hansson](https://github.com/dhh).

## License

MIT. See [LICENSE](LICENSE).
