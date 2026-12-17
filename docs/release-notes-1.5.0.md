# Multidestination Studio 1.5.0

New since **1.4.6**. Windows, macOS and Linux · OBS Studio 31.1 or later.

## New: the Cues dock plays media
The Cues dock is reworked: besides changing scenes, a cue now plays media (click track, playback, video) and stops them. One list, one GO.

- **Elements of a cue**: **Scene change** (what cues did until now), **Media** (a video or audio file) and **Stop / fade** (one media or all media). A cue is a group: for example "Post 3" = scene change + click track + video, all on one GO.
- **Start of each element**: on GO, with the previous one, after a delay, or when the previous media ends (Auto-follow).
- **Adding media**: drop files onto a cue in the Cues dock (or onto the empty area for a new cue), or **Edit cue → Add media…**. Media belong to the cue and are not listed in Sources.
- **Video** plays in an **overlay** above the program of each destination: the scene on air stays underneath and can still be changed by hand, the video keeps playing. By default full screen (aspect ratio kept) in every destination.
- **Placement per destination**: select a video element in the Cues dock: each Preview shows it over the scene; move and resize it with the handles (or Cmd/Ctrl + wheel). **Right-click → Show in** chooses the destinations.
- **Audio files** have no picture: sound only.
- **Fades**: fade in and fade out per media (picture and sound), 0.5 s by default.
- **Media lifetime**: a media plays to its end (or loops) even when the next cue starts. It stops with a **Stop / fade** element or with **Stop all**. GO on a cue whose media is already playing restarts it from the beginning.
- **Stop all** (Cues dock toolbar and right-click, Companion): stops the running cue and fades out every media, without changing the scene on air. The **Stop cue** button keeps its fade to black.
- **Properties**: double-click a media element for its OBS properties (loop, etc.).
- **Sound**: media appear in the Audio mixer and use the audio outputs (device, channels, mono, pan) like any source.
- **Ready to go**: every cue media is opened when the show loads, on its first frame.
- Existing cues and shows keep working unchanged.

## Companion module
New version `obs-studio-4.0.0-multidestination.5.tgz`: **Stop All** (cue action mode and preset) stops the running cue and fades out every cue media.

## Documentation
Unchanged since 1.4.3: see the [1.4.3 guides](https://github.com/sebts-574/multidestination-studio/tree/main/docs).

## Installation
- **Windows 10/11**: `multidestination-studio-1.5.0-windows-x64-installer.exe` (not code-signed: SmartScreen may ask for confirmation).
- **macOS**: universal `.pkg` (not signed: System Settings → Privacy & Security → Open Anyway).
- **Ubuntu 24.04**: `multidestination-studio-1.5.0-x86_64-linux-gnu.deb` (`sudo apt install ./multidestination-studio-1.5.0-x86_64-linux-gnu.deb`).
- **Companion module**: `obs-studio-4.0.0-multidestination.5.tgz`.

Close OBS before installing. Requires OBS Studio 31.1 or later.
