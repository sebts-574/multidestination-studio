# Multidestination Studio 1.4.6

New since **1.4.5**. Windows, macOS and Linux · OBS Studio 31.1 or later.

## New
- **Audio outputs per source**: send a source with sound (playback, click track…) to physical outputs: a device and a pair of channels, for example the playback on outputs 1-2 of a sound card and the click track on outputs 3-4, or on headphones. A source can go to several outputs. Each output can be set to **Mono**, with a **Pan** slider from the left to the right channel of the pair (for example the click track only in the left ear). The volume and mute of the mixer apply; OBS monitoring (headphones button) stays separate. Set it in three places:
  - **right-click a source → Audio outputs…** in the Sources dock;
  - the **🔊** button of each source in the Audio mixer;
  - **Configuration Settings → Audio routing…**: a grid with the sources in rows and every output (device and channel pair) in columns.
  
  Saved with the show. Available on Windows and macOS (not yet on Linux).

## Documentation
Unchanged since 1.4.3: see the [1.4.3 guides](https://github.com/sebts-574/multidestination-studio/tree/main/docs).

## Installation
- **Windows 10/11**: `multidestination-studio-1.4.6-windows-x64-installer.exe` (not code-signed: SmartScreen may ask for confirmation).
- **macOS**: universal `.pkg` (not signed: System Settings → Privacy & Security → Open Anyway).
- **Ubuntu 24.04**: `multidestination-studio-1.4.6-x86_64-linux-gnu.deb` (`sudo apt install ./multidestination-studio-1.4.6-x86_64-linux-gnu.deb`).
- **Companion module**: `obs-studio-4.0.0-multidestination.4.tgz` (unchanged).

Close OBS before installing. Requires OBS Studio 31.1 or later.
