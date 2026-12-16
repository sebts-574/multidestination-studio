# Multidestination Studio 1.4.4

New since **1.4.3**. Windows, macOS and Linux · OBS Studio 31.1 or later.

## Improved
- **MDS Simulator shows the program of each destination**: every layer now shows the internal program of its destination, at its resolution, without visible blending, in the Simulator and in the live view on screen. Layers of blended destinations take the proportions of the destination's program; they keep their place and width. The layer header still shows how many blended outputs the destination has.
- **Show blending** (Simulator bar, off by default): shows the blended destinations as before, with their outputs in place, overlaps and fades. Saved with the show.

## New
- **About**: **Configuration Settings → About Multidestination Studio** shows the installed version, the developer, the links to the website (mds.sebtos.com) and the source code, the license, and that the plugin is an independent project, not affiliated with the OBS Project.

## Documentation
Unchanged since 1.4.3: see the [1.4.3 guides](https://github.com/sebts-574/multidestination-studio/tree/main/docs).

## Installation
- **Windows 10/11**: `multidestination-studio-1.4.4-windows-x64-installer.exe` (not code-signed: SmartScreen may ask for confirmation).
- **macOS**: universal `.pkg` (not signed: System Settings → Privacy & Security → Open Anyway).
- **Ubuntu 24.04**: `multidestination-studio-1.4.4-x86_64-linux-gnu.deb` (`sudo apt install ./multidestination-studio-1.4.4-x86_64-linux-gnu.deb`).
- **Companion module**: `obs-studio-4.0.0-multidestination.3.tgz` (unchanged).

Close OBS before installing. Requires OBS Studio 31.1 or later.
