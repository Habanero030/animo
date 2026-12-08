# Animo

Animo is a small, cute ambient animation player for Omarchy. It is made for the "second screen" use case: put it in fullscreen on one monitor and keep working on the other, with a cozy pixel-art scene looping in the background.

![Animo screenshot](docs/screenshot.png)

## What it does

- Plays built-in pixel-art ambient scenes (campfire, night window, aquarium).
- Supports your own animations in common formats: GIF, PNG, APNG, WebP, BMP, MP4, WebM, MKV, MOV.
- Lets you add files through the system file picker or by dropping them onto the window.
- Copies imported animations into your local Animo library (`~/.local/share/animo/animations/`).
- Keeps the interface minimal: controls auto-hide so the scene can just play.
- Follows the current Omarchy theme and language.

## Scenes

![Animo scenes panel](docs/scenes.png)

Use the **Scenes** panel to switch animations, add new ones, open the library folder, or remove a user-added scene. Built-in scenes are bundled with the app and can't be removed.

## Keyboard shortcuts

| Key | Action |
| --- | --- |
| `Space` | Play / pause |
| `Left` / `Right` | Previous / next scene |
| `F` / `F11` | Toggle fullscreen |
| `A` / `Ctrl+O` | Add animations |
| `S` | Show / hide scene list |
| `+` / `-` / `0` | Speed up / slow down / reset speed |
| `Delete` | Remove selected user scene |
| `?` / `F1` | Show help |
| `Q` / `Ctrl+Q` | Quit |

## Build and test

```bash
bin/build
bin/test
```

To install locally for the current user (puts Animo in the launcher):

```bash
cmake --install build --prefix ~/.local
```

## Notes

- Video playback uses Qt Multimedia. Audio is muted by design so it stays ambient.
- The app is intentionally simple: one window, one job, keyboard-first.
- To publish a package later, add a recipe in `omacom/omarchy-pkgs` (this repo does not contain a PKGBUILD).
