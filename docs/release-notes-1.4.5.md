# Multidestination Studio 1.4.5

New since **1.4.4**. Windows, macOS and Linux · OBS Studio 31.1 or later.

## New
- **Libraries change on air too, with a fade**: choosing a file of a source library (Companion, Stream Deck) now changes it in Preview and on air at the same time. On air, the new file fades in over the old one, so every scene that uses the library shows the same file. The fade lasts 0.5 s by default; set it per library under **Destinations → (destination) → Source libraries… → Fade on air** (0 for a cut). A Companion **Group Source** button can set its own duration.
- **Cmd + scroll (macOS) / Ctrl + scroll (Windows, Linux)** on a preview resizes the selected source around the mouse pointer.

## Improved
- **Videos play in Preview before going on air**: a video dropped into a preview now shows its first frame, and **Play** in Media controls plays it in Preview, to check its placement, without having been on air first.
- **About**: **Configuration Settings → About Multidestination Studio** shows the installed version, the developer, the links to the website and the source code, the license, and that the plugin is an independent project, not affiliated with the OBS Project.

## Documentation
Unchanged since 1.4.3: see the [1.4.3 guides](https://github.com/sebts-574/multidestination-studio/tree/main/docs).

## Installation
- **Windows 10/11**: `multidestination-studio-1.4.5-windows-x64-installer.exe` (not code-signed: SmartScreen may ask for confirmation).
- **macOS**: universal `.pkg` (not signed: System Settings → Privacy & Security → Open Anyway).
- **Ubuntu 24.04**: `multidestination-studio-1.4.5-x86_64-linux-gnu.deb` (`sudo apt install ./multidestination-studio-1.4.5-x86_64-linux-gnu.deb`).
- **Companion module**: `obs-studio-4.0.0-multidestination.4.tgz` (updated: fade duration on the Group Source action). Import it in Companion like the previous one.

Close OBS before installing. Requires OBS Studio 31.1 or later.
