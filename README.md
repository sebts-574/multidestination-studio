# Multidestination Studio

**Multidestination Studio** is a plugin for [OBS Studio](https://obsproject.com) that turns OBS into a multi-output show controller. It adds independent **destinations** (an LED wall, a set of blended projectors, stage monitors, the stream), each with its own resolution, Preview and Program, all driven from one full-screen studio view with a single TAKE.

Version **1.5.0** · Windows, macOS, Linux · OBS Studio 31.1 or later · GPL-2.0-or-later

## Features

- **Destinations**: the OBS main canvas plus as many extra destinations as you need, each with its own canvas, resolution and physical output screen.
- **Shared scenes**: one scene list for every destination. Each scene chooses which destinations it covers, and each destination keeps its own version of the scene (its own sources and layout).
- **Multidestination Studio view**: a full-screen workspace in the OBS style, with stacked Preview and Program columns and docks for scenes, sources, graphics, cues, media controls, audio mixer, scene transitions and controls. Its colours follow the OBS theme (or keep the plugin's own dark colours). A studio clock and countdowns of the media on air sit between Preview and Program.
- **One TAKE for every destination**: Transition, quick transitions and the T-bar use the OBS transitions. Locked destinations, and destinations the scene does not cover, keep their Program.
- **Protected live output**: what is on air is a copy of the scene. "Modify PGM" lets you edit the live picture directly, and those edits are kept in the scene.
- **Mouse editing**: move, resize and crop (also in a Crop dialog with a preview), centre snapping, undo, reordering, several sources moved or resized together, sources edited inside their group, drag and drop of media files.
- **MDS Simulator**: a room view where layers show your destinations live (blended destinations included), to practise or prepare a show without the real screens.
- **Show folders**: every show keeps its media in Documents/Multidestination Studio/<show>; shows export to one file or travel as a folder; destination configurations can be reused from show to show.
- **Frames**: empty frames on a destination; files dropped on a frame fill it with their proportions kept.
- **Source libraries**: one shared set of files per destination (such as backgrounds) in every scene you choose, switched by file name, with your own order for Next.
- **Shows**: a Show menu to create, save, save as, rename, load, delete, export and import shows, or import another show into the loaded one (with their media), with a save prompt when you quit OBS.
- **Organisation**: scene folders (collapsible), OBS source groups, scene duplication.
- **Cues** (optional): play scenes, video and audio files one after the other or together, each element with its start (on GO, with the previous one, after a delay, or at the end of a chosen media), its transition, fades and waits; videos play in an overlay above the scene on air, placed per destination; GO (space bar), Pause / Play, Stop and Stop all.
- **Graphics** (optional): images, videos, texts, Syphon, browser sources… on air over the scenes on every destination, in folders, prepared in Preview (green) and taken with the **Overlay transition** without touching the scenes, or put on air at once (red).
- **Media controls**: every media source playing listed with a large time-left countdown.
- **Autosave**: regular backup copies of the show, re-imported from **Show → Backups**.
- **Companion / Stream Deck**: a Companion module with Multidestination Studio presets (scenes, transitions, Overlay transition, settings, cues, cue status, group source selector, graphics), and obs-websocket vendor requests (`multidestination-studio`).
- **Transitions**: every OBS transition type can be added from the studio, plus quick transitions between Preview and Program.
- **Output blending**: spread one destination across several projectors with automatic soft-edge blending, gamma, curve, black level, corner pin, a per-output aspect ratio lock and a built-in test pattern.
- **Projection**: open any destination fullscreen on its screen, or one window per projector for a blended destination.
- **Languages**: English, French and Norwegian (Bokmål), selectable independently from the OBS language.

## Installation

Download the file for your system from the [Releases](https://github.com/sebts-574/multidestination-studio/releases) page and close OBS before installing.

| System | File | Notes |
|---|---|---|
| Windows 10/11 (x64) | `multidestination-studio-1.5.0-windows-x64-installer.exe` | Installs to `C:\ProgramData\obs-studio\plugins\multidestination-studio`. The installer is not code-signed: Windows SmartScreen may ask you to confirm. |
| macOS (Apple Silicon and Intel) | the `.pkg` package (universal) | Not signed: System Settings → Privacy & Security → Open Anyway. |
| Ubuntu 24.04 (x86_64) | `multidestination-studio-1.5.0-x86_64-linux-gnu.deb` | `sudo apt install ./multidestination-studio-1.5.0-x86_64-linux-gnu.deb` |
| Bitfocus Companion | `obs-studio-4.0.0-multidestination.5.tgz` | Companion OBS Studio module with the Multidestination Studio presets: see [Companion / Stream Deck](docs/companion-module.md). |

Then open OBS and click **Multidestination Studio** in the Controls dock (or Tools → Multidestination Studio).

If you used a test version named `destinations-for-obs`, the Windows installer removes it. On macOS and Linux, remove it manually so OBS does not load both.

## Quick start

1. Open Multidestination Studio. The default destination is your OBS canvas.
2. **Destinations → New destination…**: give it a name, a resolution and an output screen.
3. Add a scene (Scenes dock **+**) and tick the destinations it should appear on.
4. Add sources in each destination's Preview, place them with the mouse.
5. Press **Transition** or **Cut**. Open the destination on its screen from the **Destinations** menu.

Documentation (PDF), in English, French and Norwegian. The PDF guides describe version 1.4.3; what is new in 1.5.0 is in the [1.5.0 release notes](docs/release-notes-1.5.0.md) and in the up-to-date [Companion guide](docs/companion-module.md).

| Document | English | Français | Norsk |
|---|---|---|---|
| User Guide (everything) | [User Guide](docs/Multidestination-Studio-1.4.3-User-Guide.pdf) | [Guide utilisateur](docs/Multidestination-Studio-1.4.3-Guide-utilisateur.pdf) | [Brukerveiledning](docs/Multidestination-Studio-1.4.3-Brukerveiledning.pdf) |
| Quick Guide (the essentials) | [Quick Guide](docs/Multidestination-Studio-1.4.3-Quick-Guide.pdf) | [Guide rapide](docs/Multidestination-Studio-1.4.3-Guide-rapide.pdf) | [Hurtigguide](docs/Multidestination-Studio-1.4.3-Hurtigguide.pdf) |
| Tutorial (learn step by step) | [Tutorial](docs/Multidestination-Studio-1.4.3-Tutorial.pdf) | [Tutoriel](docs/Multidestination-Studio-1.4.3-Tutoriel.pdf) | [Veiledning](docs/Multidestination-Studio-1.4.3-Veiledning.pdf) |
| Companion module (Stream Deck) | [Companion Module Guide](docs/Multidestination-Studio-1.4.3-Companion-Module-Guide.pdf) | — | — |

To control the studio from Bitfocus Companion or a Stream Deck, see [Companion / Stream Deck](docs/companion-module.md).

## Building from source

The project uses the [obs-plugintemplate](https://github.com/obsproject/obs-plugintemplate) build system (CMake presets, Qt 6, OBS 31.1.7 dependencies downloaded automatically).

```sh
cmake --preset windows-x64      # or macos, ubuntu-x86_64
cmake --build --preset windows-x64
```

Every push to `main` builds Windows, macOS and Linux packages in GitHub Actions. Pushing a tag such as `1.0.3` creates a draft release with all packages attached.

## Project layout

```
src/            plugin source (C++17, Qt 6)
data/locale/    en-US, fr-FR, nb-NO translations
data/effects/   blend.effect (output blending shader)
build-aux/      Windows installer script (Inno Setup)
docs/           release notes and documentation (PDF; sources in docs/guide)
```

## License

Copyright © 2026 sebts. Released under the GNU General Public License v2.0 or later (see [LICENSE](LICENSE)), as required for OBS Studio plugins.
