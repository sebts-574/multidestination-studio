# Multidestination Studio 1.4.1

New since **1.2.1**. Windows, macOS and Linux · OBS Studio 31.1 or later.

## New

### MDS Simulator
**Destinations → MDS Simulator…** shows your room on one screen. Each **layer** shows one destination live, already blended if it is a blended destination, so you can practise at home or prepare a show without the real screens. Layers keep the proportions of their destination and are placed in a 16:9 room: resize them with handles on the corners and sides, or type their size and position to give several layers exactly the same size; right-click to change the destination or duplicate a layer. **Show on screen** puts the room in full screen on any screen, as a locked live view. The layout is saved with the show and can also be exported and imported on its own (.mdslayout).

### Show folders
Every show has its folder in **Documents/Multidestination Studio/<show>**. Media files added to the show are copied into it and used from there; **Save show** removes the files the show no longer uses. The **Show** menu can export a show with all its media to one file (.mdsshow), import it, import a show folder copied from another computer, and open the show folder. **Show → Delete show…** deletes the loaded show, and can move its folder to the trash.

### Destination configurations
**Destinations → Export / Import destination configuration…** saves and reuses the destinations of a show (resolution, output screen, output blending, default OBS destination on or off). Each **New show** asks whether to start from blank or from a destination configuration.

### Cues: GO with the space bar
Each scene of a cue can start **automatically** or **on GO**. In the studio, **Space** (or the new **GO** button of the Cues dock) goes on to the next scene of a waiting cue, or launches the cue in Preview and puts the next cue in Preview, ready for the next GO.

## Improved
- **Show → Import… / Export…** (plain OBS scene collections) are replaced by **Export show / Import show**, which carry the media files; a plain scene collection goes through the OBS **Scene Collection** menu.
- **One save question, when quitting OBS**: closing Multidestination Studio no longer asks to save the show. If the show has changed, the question comes once, when you quit OBS (and before loading or creating another show). **Don’t save** drops the changes, in the OBS scene collection of the show as well.

## Documentation
New: a short **Quick Guide** and a step-by-step **Tutorial**, and every document now in English, French and Norwegian.

| Document | English | Français | Norsk |
|---|---|---|---|
| User Guide | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.1-User-Guide.pdf) | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.1-Guide-utilisateur.pdf) | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.1-Brukerveiledning.pdf) |
| Quick Guide | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.1-Quick-Guide.pdf) | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.1-Guide-rapide.pdf) | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.1-Hurtigguide.pdf) |
| Tutorial | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.1-Tutorial.pdf) | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.1-Tutoriel.pdf) | [PDF](https://github.com/sebts-574/multidestination-studio/blob/main/docs/Multidestination-Studio-1.4.1-Veiledning.pdf) |

## Installation
- **Windows 10/11**: `multidestination-studio-1.4.1-windows-x64-installer.exe` (not code-signed: SmartScreen may ask for confirmation).
- **macOS**: universal `.pkg` (not signed: System Settings → Privacy & Security → Open Anyway).
- **Ubuntu 24.04**: `multidestination-studio-1.4.1-x86_64-linux-gnu.deb` (`sudo apt install ./multidestination-studio-1.4.1-x86_64-linux-gnu.deb`).

Close OBS before installing. Requires OBS Studio 31.1 or later.
