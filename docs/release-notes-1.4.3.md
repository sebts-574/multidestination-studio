# Multidestination Studio 1.4.3

New since **1.4.1**. Windows, macOS and Linux · OBS Studio 31.1 or later.

## New

### Source libraries
**Destinations → (destination) → Source libraries…** keeps the files you switch between on one destination, such as its backgrounds, in one place for all its scenes. A library is one shared group, placed in the scenes you tick: add a file once and it is in every one of them, and it keeps the same place and size in all of them. Each file becomes a source named after it, at its original size and centred, like a dropped file; one is shown at a time, in Preview, and goes on air at the next transition. Drag the files into the order you want for **Next**, whatever their order in a scene. Sources already in the show can be added with **Add existing source…**. A library can also be added to the current scene straight from the Sources dock: **+ → Source library → (library)**. With Companion, each file has its own button (**Group: show …**), found by its name, and **Group** follows the library order.

### Import into this show
**Show → Import into this show…** replaces the content of the loaded show with another show of this computer, a .mdsshow file or a show folder, and keeps its name. Use it to start a new show from an existing one.

### Export and import a single scene
**Export scene…** (right-click a scene, or the **Show** menu) saves one scene to a .mdsscene file: the scene, its version in each destination, all its sources with their settings, filters and transforms (groups, frames and libraries included), and their media files. **Show → Import a scene…** adds it to the loaded show; its media files are copied into the show folder. Destinations are found by a hidden identifier that follows them when renamed and travels with exported destination configurations (by name for older shows), and a source that already exists in the show with the same name and type is shared instead of duplicated.

### Rename show
**Show → Rename show…** renames the loaded show; its show folder follows.

### Default destination configuration
**Configuration Settings → Default destination configuration…** sets the destination configuration of this computer: every new show starts with it, without asking.

## Improved
- **MDS Simulator live view in its own window**: **Show on screen** no longer takes over the Simulator window. The live view covers the chosen screen while the Simulator stays open; **Close live view** (or Esc in the live view) closes it, and it closes by itself if its screen is unplugged. On macOS, it no longer opens in a separate full-screen Space.

- **macOS menus**: the studio's menu bar is now in its own window, with solid menus, instead of the translucent macOS menu bar.

## Fixed
- Clicking a row in a group could slide the Sources list sideways, hiding the group arrows and the start of the names. Lists no longer scroll sideways; long names end with “…”.
- Clicking a source inside a frame could also select the frame group in the Sources dock (and move both). Sources added to a frame or a library now get their own number; existing shows are fixed when they are loaded.

## Documentation
Updated for 1.4.3, in English, French and Norwegian, plus a Companion Module Guide in English.

| Document | English | Français | Norsk |
|---|---|---|---|
| User Guide | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.3-User-Guide.pdf) | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.3-Guide-utilisateur.pdf) | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.3-Brukerveiledning.pdf) |
| Quick Guide | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.3-Quick-Guide.pdf) | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.3-Guide-rapide.pdf) | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.3-Hurtigguide.pdf) |
| Tutorial | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.3-Tutorial.pdf) | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.3-Tutoriel.pdf) | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.3-Veiledning.pdf) |
| Companion Module Guide | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.3-Companion-Module-Guide.pdf) | — | — |

## Installation
- **Windows 10/11**: `multidestination-studio-1.4.3-windows-x64-installer.exe` (not code-signed: SmartScreen may ask for confirmation).
- **macOS**: universal `.pkg` (not signed: System Settings → Privacy & Security → Open Anyway).
- **Ubuntu 24.04**: `multidestination-studio-1.4.3-x86_64-linux-gnu.deb` (`sudo apt install ./multidestination-studio-1.4.3-x86_64-linux-gnu.deb`).
- **Companion module**: `obs-studio-4.0.0-multidestination.3.tgz` (unchanged).

Close OBS before installing. Requires OBS Studio 31.1 or later.
