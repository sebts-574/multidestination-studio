# Multidestination Studio 1.5.0

**Major release.** New since **1.4.6**. Windows, macOS and Linux · OBS Studio 31.1 or later.

1.5.0 is the biggest update of Multidestination Studio so far: a redesigned interface that follows the OBS theme, a Cues dock that plays media, a new Graphics dock with its own **Overlay transition**, media countdowns, a studio clock, autosave with backups, and a new Companion module.

> **Companion users:** this release comes with a **new version of the Companion module** (`obs-studio-4.0.0-multidestination.5.tgz`). Install it and switch your OBS connection to it — see [Companion module](#companion-module) below.

## New: redesigned interface
The studio and every plugin window get a new, modern but light look.

- **Colors follow the OBS theme** (Yami, Grey, Acri, Classic, Rachni, Light) and change with it. **Settings → Appearance…** keeps the plugin's own dark colors instead. Other themes (System, custom) use the plugin colors. Preview green, Program red and GO stay the same everywhere.

- **Studio**: column titles **Preview** (green dot) and **Program** (red dot), centered above their column; each tile has icon buttons (full size, lock) and, in Program, the name of the scene on air. Outlines: active Preview tile green, Program tiles red. **Transition** is the main button; quick transitions are pills.
- **Cues dock**: a big **GO** at the top with **Pause / Play**, **Stop** and **Stop all**, and a status line (running cue and element, or next cue). Each element shows its type, its start, its fades and, for a playing media, its time and a progress bar. Toolbar at the bottom: **+ Cue**, **+ Media**, edit, delete, move up / down.
- **Cue editor**: the list of elements on the left, the settings of the selected element on the right (start, transition, fades, then, destinations, audio outputs).
- **Icons**: line icons in the plugin colors replace the colored emoji icons (Media controls, Audio mixer, cue states, Cues dock toolbar).
- **Library**: files with thumbnails (images), the file in Preview outlined in green, the file on air in red.
- **Manage destinations**: tags **blended** and **locked**.
- **About** and every other dialog follow the new style. The **Inter** font is included (SIL Open Font License).
- OBS windows opened from the studio (source properties, filters) take a light version of the style (background, buttons, fields); the parts specific to OBS keep the OBS theme.

## New: the Cues dock plays media
The Cues dock is reworked: besides changing scenes, a cue now plays media (click track, playback, video) and stops them. One list, one GO.

- **Elements of a cue**: **Scene change** (what cues did until now), **Media** (a video or audio file) and **Stop / fade** (one media or all media). A cue is a group: for example "Post 3" = scene change + click track + video, all on one GO.
- **Start of each element**: on GO, with the previous one, after a delay, or at the end of a chosen media (see below).
- **Adding media**: drop files onto a cue in the Cues dock (or onto the empty area for a new cue), **+ Media** in the dock toolbar, or **+ Media…** in the cue editor. Media belong to the cue and are not listed in Sources.
- **Video** plays in an **overlay** above the program of each destination: the scene on air stays underneath and can still be changed by hand, the video keeps playing. By default full screen (aspect ratio kept) in every destination.
- **Placement per destination**: select a video element in the Cues dock: each Preview shows it over the scene; move and resize it with the handles (or Cmd/Ctrl + wheel). **Right-click → Show in** chooses the destinations.
- **Audio files** have no picture: sound only.
- **Start "At end of"**: any element of a cue (scene change, media, stop / fade) can start when a chosen media ends: a media of the cue, or the media of a scene of the cue. It replaces "Then: at media end"; cues of older shows are converted when the show opens.
- **Media length** shown on each media element (list and settings), to set waits.
- **Fades**: fade in and fade out per media (picture and sound), 0.5 s by default.
- **Placing a playing media**: changes made in Preview go on air with the **Overlay transition** button (the new place fades in over the old one, same length as the transition; destinations where nothing moved do not change), or at the next GO of the cue.
- **Media lifetime**: a media plays to its end (or loops) even when the next cue starts. It stops with a **Stop / fade** element or with **Stop all**. GO on a cue whose media is already playing restarts it from the beginning.
- **Stop** (next to GO, right-click, Companion): stops the running cue (or the last one started) and fades out its media. The scene on air stays: no more fade to black.
- **Pause / Play** (one button next to GO, right-click, Companion): pauses the running cue (or the last one started): its media and its waits. Play, or GO, resumes where it was.
- **Stop all** (top of the Cues dock and right-click, Companion): stops the running cue and fades out every media, without changing the scene on air.
- **Properties**: double-click a media element for its OBS properties (loop, etc.).
- **Sound**: media appear in the Audio mixer and use the audio outputs (device, channels, mono, pan) like any source.
- **Ready to go**: every cue media is opened when the show loads, on its first frame.
- Existing cues and shows keep working unchanged.

## New: Graphics dock

Put graphics (image, video, text, Syphon, browser…) on air over the scenes, live, without adding them scene by scene. Optional, off by default: **Settings → Cues and graphics…** (one switch for the Cues dock, one for the Graphics dock; what a disabled dock holds stays saved with the show).

- **One graphic, every screen**: a graphic shows on all its destinations (all by default) and on the scenes you choose (all by default). It sits above the scene and under the cue media.
- **Green / red**: green prepares the graphic in Preview; the new **Overlay transition** button (under **Transition**) puts on air exactly what is green — it adds and removes graphics, fading with the current transition — without touching the scenes. Red puts a graphic on air at once (and keeps it in Preview); turning red off takes it off both. **Transition** now only changes scenes. A scene that is not chosen for a graphic makes it fade out with the transition.
- **Overlay quick transitions**: the + menu of the quick transitions starts with **Overlay transition ▸** (Cut or Fade). It adds a quick transition marked “(overlay)”, such as “Fade (overlay) (500ms)”, that works like **Overlay transition** with its own duration.
- **Folders**: a graphic takes the scenes and destinations of its folder, unless it has its own (right-click → Scenes and destinations…). Folders have green and red too: everything in the folder at once. Drop files on a folder to add them, ready to go.
- **Videos** (with transparency): in Preview only, they show their first frame, paused (play them from Media controls); they start from the beginning when they go on air. Loop or not, per graphic. Without loop, a video on air leaves Program by itself at its end: cut by default, or a fade-out that ends with the video (right-click → End of media). They show in Media controls.
- **Like sources in the Previews**: click a graphic to select it (handles, snapping guides), right-click for its menu (on air, Preview, properties, filters, transform, audio output, scenes and destinations, loop, folder, rename, remove). Click next to it to go back to the scene. Full screen by default on each destination (text: original size, centered). Changes go to Program with the **Overlay transition**, or with red.
- Graphics are managed in their own dock only: they never appear in the Sources dock.

## New: Media controls and countdowns

- **Media controls dock**: every media source (video, audio) playing or paused is listed without selecting it — scene, cue and graphic media — with its scene, cue or graphic tag, a large time-left countdown (amber in the last 10 s, red in the last 5 s, grey when paused), play / pause, stop, position and elapsed / total time. Images, web pages and texts are not listed.
- **Countdowns in the studio**: under the T-bar, one card per media source on air (scenes, cues and graphics): its name, its time left (same colors) and a thin progress bar. Three at most, then “+N”. Cards fade in and out. **Settings → Countdowns…**: show or hide them (shown by default) and size (50–200 %), proportions kept.

## New: studio clock

- A clock above **Modify the PGM**, shown by default.
- **Settings → Clock…**: show or hide it, 24-hour or 12-hour format (default: same as the computer), time zone (default: the computer's), seconds (shown by default), and size (50–200 %). The clock keeps its proportions and its place at any size.

## New: default dock layout

- Scenes, Sources, Graphics, Cues (when enabled), Media controls above the Audio mixer, Transitions, Controls. Applied with **Docks → Reset docks**.

## New: autosave

- Every 5 minutes, if something has changed, a dated backup copy of the show (`.mdsshow`) is written to `Documents/Multidestination Studio/<show>/Autosave`. It does not contain the media: it uses the files in the show's `Media` folder. When the list of media changes, a complete `.mdsshow` (media included) is also written, in the background. The saved show is never touched. The last 10 copies and the last 2 complete copies are kept.
- **Show → Backups**: the copies, newest first; choosing one imports it as a new show (“<show> (19.12 20:45)”), the open show is not touched. **Autosave…** (turn it off, interval 1–60 min, on by default) and **Open the Autosave folder** are in the same menu.
- **Show → Import…** now groups the three show imports.

## Improved: MDS Simulator

- The view stops just under the lowest layer, so a lower Simulator window keeps the layers large. **Whole room** shows the whole room again (to place a layer lower down). Show on screen always shows the whole room.

## Companion module
**New version `obs-studio-4.0.0-multidestination.5.tgz`** (replaces `…multidestination.4`). Required for the new buttons and actions of 1.5.0.

What's new:
- **Cleaner buttons**: no more title lines — the scene, cue, transition or source name alone. Scene to Preview buttons have green text, Scene to Program buttons red text; full green / red background when in Preview / on air.
- **Graphics to Preview / Graphics to Program**: one button per graphic and per folder of the Graphics dock (a folder shows its number of graphics); press to turn on, press again to turn off.
- **Overlay transition** in the Transition section, next to **Transition**.
- **GO**, **Pause / Play** (shows PLAY while paused), **Stop** and **Stop all**, like the studio buttons.
- **Running cue status**: the cue name and the time of its media (elapsed / total).
- **Groups and libraries**: the source shown and its position (2 / 4); new variable `$(obs:mds_group_<group>_position)`.

How to update:
1. In Companion, **Modules → Import module package**, choose `obs-studio-4.0.0-multidestination.5.tgz`.
2. In **Connections**, open your OBS connection and set its module version to **4.0.0-multidestination.5**. Importing alone does not change the version a connection uses.
3. Buttons already on your pages keep working, but keep their old look (Companion copies a preset when you place it). Drag the new presets from **Buttons → Presets → Multidestination Studio** to get the new style and the Graphics buttons.

The full guide: [Companion module](https://github.com/sebts-574/multidestination-studio/blob/main/docs/companion-module.md).

## Documentation
All guides are updated for 1.5.0: User Guide, Quick Guide and Tutorial in English, French and Norwegian, and the Companion Module Guide in English (PDF, [docs](https://github.com/sebts-574/multidestination-studio/tree/main/docs)), and the [Companion guide](https://github.com/sebts-574/multidestination-studio/blob/main/docs/companion-module.md). Some screenshots still show the 1.4 interface.

## Installation
- **Windows 10/11**: `multidestination-studio-1.5.0-windows-x64-installer.exe` (not code-signed: SmartScreen may ask for confirmation).
- **macOS**: universal `.pkg` (not signed: System Settings → Privacy & Security → Open Anyway).
- **Ubuntu 24.04**: `multidestination-studio-1.5.0-x86_64-linux-gnu.deb` (`sudo apt install ./multidestination-studio-1.5.0-x86_64-linux-gnu.deb`).
- **Companion module**: `obs-studio-4.0.0-multidestination.5.tgz`.

Close OBS before installing. Requires OBS Studio 31.1 or later.
