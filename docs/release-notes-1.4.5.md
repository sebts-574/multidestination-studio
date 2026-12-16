# Multidestination Studio 1.4.5

New since **1.4.4**. Windows, macOS and Linux · OBS Studio 31.1 or later.

## New
- **Libraries change on air too, with a fade**: showing a file of a source library, from Companion, the Stream Deck or the eye in the Sources dock, now changes it in Preview and on air at the same time. On air, the new file fades in over the old one, so every scene that uses the library shows the same file. The fade lasts 0.5 s by default; set it per library under **Destinations → (destination) → Source libraries… → Fade on air** (0 for a cut). A Companion **Group Source** button can set its own duration.
- **Destination source**: a new source type, **Destination (Multidestination Studio)**, shows the picture of a destination in any scene: its internal program (without blending) or its Preview, to choose in the source properties. No sound. A destination placed in its own picture shows black instead of an endless mirror.
- **Cmd + scroll (macOS) / Ctrl + scroll (Windows, Linux)** on a preview resizes the selected source around the mouse pointer, with the mouse wheel or with two fingers on a touchpad. A touchpad pinch alone does nothing: hold the key first.

## Improved
- **Videos play in Preview before going on air**: a video dropped into a preview, or clicked in the Sources dock, shows its first frame, and **Play** in Media controls plays it in Preview, to check its placement, without having been on air first.

## Fixed
- Adding a source library to another scene (Sources dock **+**, or ticking a scene in the library window) put it at the top left and copied that place to all its other scenes. It now takes the place it already has in its other scenes; nothing is overwritten.

## Companion module
A new Companion module comes with this release: `obs-studio-4.0.0-multidestination.4.tgz`. Its **Multidestination Studio - Group Source** action has a new field, **Fade on air for a library, in ms**: leave it empty to use the library's fade, 0 for a cut, or a duration for this button only. To update: in Companion, **Modules → Import module package** and choose the file, then open your OBS Studio connection under **Connections** and set its module version to **4.0.0-multidestination.4**. Importing alone does not switch the connection to the new version.

## Documentation
Unchanged since 1.4.3: see the [1.4.3 guides](https://github.com/sebts-574/multidestination-studio/tree/main/docs).

## Installation
- **Windows 10/11**: `multidestination-studio-1.4.5-windows-x64-installer.exe` (not code-signed: SmartScreen may ask for confirmation).
- **macOS**: universal `.pkg` (not signed: System Settings → Privacy & Security → Open Anyway).
- **Ubuntu 24.04**: `multidestination-studio-1.4.5-x86_64-linux-gnu.deb` (`sudo apt install ./multidestination-studio-1.4.5-x86_64-linux-gnu.deb`).
- **Companion module**: `obs-studio-4.0.0-multidestination.4.tgz` (see Companion module above).

Close OBS before installing. Requires OBS Studio 31.1 or later.
