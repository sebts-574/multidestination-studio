"""Multidestination Studio - User Guide, English."""
from guide_kit import *  # noqa: F401,F403

TITLE = "User Guide"


def content():
    s = []
    # 1 -------------------------------------------------------------
    s += [P("1. What is Multidestination Studio?", h1)]
    s += [P("At a conference, a concert or a church service, the video team rarely sends the same picture "
            "everywhere. The LED wall behind the stage, a pair of projectors on the side screens, the "
            "confidence monitor for the speaker and the live stream all need different content, at "
            "different resolutions, switched at the same moment.")]
    s += [P("<b>Multidestination Studio</b> is a free plugin for OBS Studio that does exactly this. It adds "
            "independent <b>destinations</b> to OBS, each with its own canvas, resolution, Preview and "
            "Program, and lets you run all of them from one studio window with a single <b>Transition</b>. "
            "You keep everything you already know from OBS: sources, filters, transitions, audio, streaming "
            "and recording.")]
    s += [P("What it gives you", h2)]
    s += bullets([
        "<b>Several outputs, one operator.</b> Every destination has its own picture, but one scene list and one "
        "Transition drive them all.",
        "<b>A different layout per screen.</b> The same scene can show a full-screen camera on the stream, a wide "
        "graphic on the LED wall and nothing at all on the projectors.",
        "<b>Projector blending built in.</b> Spread one destination across several projectors with soft-edge "
        "blending, gamma, black level and keystone correction.",
        "<b>A safe live output.</b> Changes you prepare in Preview never touch what is on air, unless you decide "
        "to edit the Program directly.",
        "<b>Cues</b> (optional): play scenes, video and audio files one after the other or together, with "
        "waits, fades and per-element starts (on GO, after a delay, or at the end of a media); GO, Pause / Play, "
        "Stop and Stop all.",
        "<b>Graphics</b> (optional): logos, lower thirds, videos, browser sources… on air over the scenes of "
        "every destination, prepared in Preview and taken with their own <b>Overlay transition</b>.",
        "<b>Show tools</b>: a clock and media countdowns in the studio, every playing media in Media controls, "
        "autosave with backups.",
        "<b>Companion and Stream Deck</b>: a ready-made Companion module with buttons for scenes, transitions, "
        "settings, cues, graphics and a group source selector.",
    ])
    s += [P("Requirements", h2)]
    s += table([
        ["Item", "Requirement"],
        ["OBS Studio", "Version 31.1 or later"],
        ["Systems", "Windows 10/11 (64-bit), macOS (Apple Silicon and Intel), Ubuntu 24.04 (x86_64)"],
        ["Hardware", "One graphics card able to render every destination at your OBS frame rate. Each extra "
                     "screen used for output must be connected to the computer."],
        ["Companion (optional)", "A recent Bitfocus Companion, to control the studio from a Stream Deck "
                                 "(chapter 12)."],
        ["Languages", "English, French, Norwegian (Bokmål)"],
    ], [38, 127])

    # 2 -------------------------------------------------------------
    s += [PageBreak(), P("2. Key concepts", h1)]
    s += [ConceptDiagram(), Spacer(1, 6)]
    s += table([
        ["Concept", "Meaning"],
        ["Destination", "An independent video output with its own canvas and resolution: a screen, an LED wall, "
                        "a group of blended projectors. The <b>default destination</b> is the OBS main canvas, "
                        "the one OBS streams and records."],
        ["Scene", "Scenes are shared. A scene lists the destinations it <b>covers</b>; each covered destination "
                  "has its own version of the scene, with its own sources and layout."],
        ["Folder", "Scenes can be arranged in folders. A folder only organises the list: it is never taken "
                   "live."],
        ["Preview / Program", "As in the OBS Studio Mode: Preview shows what is coming next, Program shows what "
                              "is live. Each destination has both."],
        ["Transition", "Sends the Preview scene to Program on every destination it covers, at the same moment, "
                       "with the OBS transition. <b>Quick transitions</b> and the <b>T-bar</b> do the same with "
                       "another transition or by hand."],
        ["Lock", "A locked destination ignores transitions and keeps its current Program."],
        ["Modify PGM", "Program shows a copy of the scene taken live. Modify PGM lets you edit that live "
                       "picture directly; the changes are also kept in the scene."],
        ["Output blending", "A destination split across several outputs (usually projectors) whose overlaps are "
                            "softly blended to look like one seamless image."],
        ["Cue", "A list of scenes taken live one after the other, each with its own waits and transition."],
    ], [35, 130])
    s += callout("A destination that a scene does not cover is not affected when that scene is taken: it simply "
                 "keeps showing its current Program. This lets you change one screen without touching the "
                 "others.", "Good to know")

    # 3 -------------------------------------------------------------
    s += [PageBreak(), P("3. Installation and first launch", h1)]
    s += [P("Close OBS, then install the package for your system, downloaded from the project's GitHub "
            "Releases page.")]
    s += table([
        ["System", "Package", "Notes"],
        ["Windows", "multidestination-studio-1.4.1-windows-x64-installer.exe",
         "The installer is not code-signed: Windows SmartScreen or Defender may ask you to confirm."],
        ["macOS", "Universal .pkg package", "Not signed: open System Settings → Privacy &amp; Security → Open "
                                            "Anyway."],
        ["Ubuntu", "multidestination-studio-1.4.1-x86_64-linux-gnu.deb", "sudo apt install ./ followed by the "
                                                                         "file name."],
        ["Companion", "obs-studio-4.0.0-multidestination.5.tgz", "Optional: the Companion module (chapter 12)."],
    ], [22, 70, 73])
    s += [P("Start OBS. A <b>Multidestination Studio</b> button appears in the OBS <b>Controls</b> dock, next to "
            "<b>Studio Mode</b>. The same command is in the <b>Tools</b> menu, and you can assign a hotkey to it "
            "in OBS Settings → Hotkeys.")]
    s += shot("The Multidestination Studio button in the OBS Controls dock.", 55, "shot01.png")
    s += [P("Multidestination Studio opens full screen on Windows and Linux, and in a large window on macOS. "
            "When it opens, OBS Studio Mode is switched on (and switched off again when you leave, if it was "
            "off), so that the default destination also has a real Preview and Program.")]
    s += [P("The studio is a window of its own, like an OBS projector: it has its own entry in the taskbar "
            "(the Dock and Mission Control on macOS). After minimizing it, click that entry to come back. To "
            "leave the studio, use <b>File → Exit Multidestination Studio</b>, the <b>Quit</b> button in the "
            "top-right corner (full screen), the <b>Exit</b> button in the Controls dock, or <b>Esc</b>.")]
    s += [P("OBS windows opened from the studio (source properties, filters, transition properties) open over "
            "it. When the OBS window is restored after being minimized, the studio comes back in front; to work "
            "in the OBS window, click it or choose it with Alt+Tab (Cmd+Tab on macOS).")]
    s += callout("To have the studio open automatically every time OBS starts, turn on <b>Configuration "
                 "Settings → Startup Settings → Launch Multidestination Studio on startup</b>.")

    # 4 -------------------------------------------------------------
    s += [PageBreak(), P("4. A tour of the studio", h1)]
    s += shot("The Multidestination Studio window with three destinations.", 95, "studio-window.png")
    s += [P("Menus", h2)]
    s += table([
        ["Menu", "Contents"],
        ["File", "Exit Multidestination Studio."],
        ["Edit", "Undo, copy and paste, group, remove, transform, order, properties and filters for the selected "
                 "source (chapter 7)."],
        ["Destinations", "One submenu per destination, Manage destinations, Output blending, New destination, "
                         "export and import of destination configurations (chapters 5 and 10), MDS Simulator "
                         "(chapter 14)."],
        ["Docks", "Show or hide each dock, Reset docks, Fullscreen (F11)."],
        ["Show", "New, Save, Save as, Rename, Load, Delete, Export show; Import… (show file, show folder, into "
                 "this show); export and import of a scene; Backups (autosave); Open show folder (chapter 15)."],
        ["Configuration Settings", "After a transition, Destinations shown, Cues and graphics, Startup Settings, "
                                   "Default destination configuration, Language, Appearance, Clock, Countdowns, "
                                   "Audio routing (chapter 13)."],
    ], [42, 123])
    s += [P("Next to the menus, an information hint reminds you that <b>F11</b> switches full screen on or "
            "off. In full screen, moving the mouse to the top-right corner reveals <b>Minimize</b>, <b>Exit "
            "fullscreen</b> and <b>Quit</b>; they disappear when the mouse moves away.")]
    s += shot("Top-right window controls in full screen, and the F11 hint next to the menus.", 40, "shot03.png")
    s += [P("Preview and Program", h2)]
    s += [P("The <b>Preview</b> column (left) and the <b>Program</b> column (right) show one tile per "
            "destination, stacked and scaled to fit the window. Each tile has a header with the destination "
            "name and resolution (in Program, also the scene on air) and two buttons:")]
    s += bullets([
        "<b>Enlarge</b> shows only this destination, much larger, for precise placement. <b>Show all</b> brings "
        "the other destinations back.",
        "<b>Lock</b> (Preview only) keeps this destination out of transitions.",
    ])
    s += [P("When space is short, the buttons shrink to their icons and the name text scales down so it always "
            "remains complete. Between the columns are <b>Modify PGM</b>, then <b>Transition</b> with its "
            "<b>⋮</b> menu, the <b>Quick transitions</b> and the <b>T-bar</b> (chapter 8).")]
    s += shot("A tile header: destination name, Enlarge and Lock (unlocked and locked).", 35, "shot04.png")
    s += [P("Docks", h2)]
    s += [P("By default the docks sit at the bottom of the window, in this order: <b>Scenes</b>, <b>Sources</b>, "
            "<b>Graphics</b> and <b>Cues</b> (when these features are on), <b>Media controls</b> above the "
            "<b>Audio mixer</b>, <b>Scene transitions</b> and <b>Controls</b>. They can be moved, resized, floated "
            "or closed like OBS docks; the arrangement is saved with your scene collection. <b>Docks → Reset "
            "docks</b> restores the default layout.")]
    s += table([
        ["Dock", "Role"],
        ["Scenes", "The shared scene list, with folders: add, remove, settings, filters, new folder, reorder."],
        ["Sources", "Sources of the active tile (the destination you clicked last), with groups: add, remove, "
                    "properties, new folder, reorder; eye and lock on each source."],
        ["Graphics", "Optional: graphics on air over the scenes, in folders, with green (Preview) and red "
                     "(Program) (chapter 9)."],
        ["Cues", "Optional: cues with GO, Pause / Play, Stop and Stop all (chapter 9)."],
        ["Media controls", "Every media source playing or paused, with a large time-left countdown (chapter 11)."],
        ["Audio mixer", "Meters, faders, mute and monitoring for the active audio sources."],
        ["Scene transitions", "Choose the OBS transition, its duration and properties, or remove it."],
        ["Controls", "Start or stop streaming and recording, exit the studio."],
    ], [35, 130])
    s += [P("Between Preview and Program", h2)]
    s += [P("The middle column holds, from top to bottom: the <b>clock</b>, <b>Modify PGM</b>, "
            "<b>Transition</b> with its <b>⋮</b> menu, <b>Overlay transition</b>, the <b>quick transitions</b>, "
            "the <b>T-bar</b>, and the <b>countdowns</b> of the media on air (chapter 8).")]
    s += bullets([
        "<b>Clock</b>: the time of the computer (or of a chosen time zone), with or without seconds, 24-hour or "
        "12-hour. <b>Configuration Settings → Clock…</b> hides it or changes its size (50–200 %); it keeps its "
        "proportions and its place.",
        "<b>Countdowns</b>: one card per media source on air (scenes, cues and graphics) with its name, its time "
        "left and a progress bar. Amber in the last 10 seconds, red in the last 5, grey when paused; three at "
        "most, then “+N”. Cards fade in and out. <b>Configuration Settings → Countdowns…</b> hides them or "
        "changes their size.",
    ])
    s += [P("The colours of the studio and of the plugin windows follow the OBS theme (Yami, Grey, Acri, Classic, "
            "Rachni, Light). <b>Configuration Settings → Appearance…</b> keeps the plugin's own dark colours "
            "instead. Preview green and Program red stay the same everywhere.")]

    # 5 -------------------------------------------------------------
    s += [PageBreak(), P("5. Destinations", h1)]
    s += [P("Creating a destination", h2)]
    s += steps([
        "Choose <b>Destinations → New destination…</b>.",
        "Enter a <b>name</b> and a <b>resolution</b>. Choosing an <b>output screen</b> fills in the resolution "
        "of that screen automatically.",
        "Tick <b>Add to existing scenes</b> if the new destination should appear in every scene you already "
        "have. Leave it unticked to add it to scenes one by one.",
        "Click <b>Create</b>. The destination appears in Preview and Program for every scene that covers it.",
    ])
    s += [P("When <b>All destinations, all the time</b> is on (chapter 13), a note under the checkbox reminds you "
            "that the new destination will be visible under every scene; where it was not added, it shows "
            "<b>Not in this scene</b> and nothing is placed on it.")]
    s += shot("The New destination dialog, with the note shown when All destinations, all the time is on.", 60,
              "shot05.png")
    s += [P("The Destinations menu", h2)]
    s += [P("Each destination has its own submenu:")]
    s += table([
        ["Command", "What it does"],
        ["Settings…", "Rename, change the resolution or the output screen."],
        ["Output blending…", "Split this destination across several projectors (chapter 10)."],
        ["Open fullscreen", "Shows the Program of the destination full screen on its output screen. For a "
                                 "blended destination: one full-screen window per projector."],
        ["Open windowed", "Shows the Program in a normal window, for checking or for capture."],
        ["Close projection", "Closes the full-screen or windowed output."],
        ["Delete", "Deletes the destination and its layouts in every scene, after confirmation."],
    ], [42, 123])
    s += [P("A full-screen output stays on top of its screen, whatever you do in OBS or in the studio, and does "
            "not take the focus. If its screen is disconnected, the output hides and comes back by itself when "
            "the screen returns. Click an output to give it the focus: <b>Esc</b> then closes it, and a "
            "double-click switches between full screen and window. The mouse pointer is hidden on output "
            "screens. On macOS, an output covers its whole screen, menu bar and Dock included, and stays in place "
            "on every Space: another app in full screen or a switch between OBS windows does not move or hide it. "
            "Leave “Displays have separate Spaces” as you prefer.")]
    s += shot("The Destinations menu with a destination submenu open.", 60, "shot06.png")
    s += [P("Managing all destinations", h2)]
    s += [P("<b>Destinations → Manage destinations…</b> shows every destination in one window. Select a "
            "destination on the left to change its name, resolution, output screen and lock, and to tick or untick "
            "the scenes it appears in; the window shows how many scenes cover it. Click <b>Apply</b> to save the "
            "changes; unticking a scene asks for confirmation, because the layout of that scene on this destination "
            "is deleted. The same window gives direct access to Output blending, fullscreen projection, Delete "
            "(Deactivate or Activate for the default destination) and New destination.")]
    s += shot("The Manage destinations window.", 80, "shot07.png")
    s += [P("The default destination", h2)]
    s += [P("The default destination is the OBS main canvas: its resolution is set in OBS Settings → Video, and "
            "it is what OBS streams and records. If you do not need it, choose <b>Deactivate &amp; hide</b> in its "
            "submenu: it disappears from the studio, its scenes are kept for later, and streaming and recording "
            "are disabled until you reactivate it.")]
    s += [P("Destination configurations", h2)]
    s += [P("A <b>destination configuration</b> keeps the destinations of a show so that you can reuse them in "
            "another show: name, resolution, output screen, lock and all the output blending settings, and "
            "whether the default OBS destination is active. <b>Destinations → Export destination "
            "configuration…</b> saves them in a <b>.mdsdest</b> file (in Documents/Multidestination Studio/"
            "Destination configs by default); <b>Import destination configuration…</b> adds them to the show, or "
            "replaces its destinations. Each <b>New show</b> asks whether to start from blank or from a "
            "destination configuration, unless this computer has a <b>default destination configuration</b> "
            "(chapter 13): then the new show starts with it, without asking.")]

    # 6 -------------------------------------------------------------
    s += [PageBreak(), P("6. Scenes", h1)]
    s += [P("Scenes are shared by all destinations. A scene decides <b>which destinations it covers</b>; each "
            "covered destination has its own version of the scene with its own sources.")]
    s += [P("Creating a scene", h2)]
    s += [P("Click <b>+</b> in the Scenes dock. Give the scene a name and tick the destinations under <b>Show "
            "this scene on</b> (all are ticked by default). Scenes created directly in OBS, by a Stream Deck or "
            "through obs-websocket open the same dialog.")]
    s += shot("The scene dialog with its list of destinations.", 60, "shot08.png")
    s += [P("Changing which destinations a scene covers", h2)]
    s += [P("Double-click a scene, use the gear button, or right-click → <b>Name and destinations…</b> to open "
            "the same dialog. Unticking a destination "
            "deletes the layout of that scene on that destination, so you are asked to confirm.")]
    s += [P("Selecting and organising", h2)]
    s += bullets([
        "<b>Select</b>: click a scene. Ctrl + click (Cmd + click on macOS) adds or removes a scene from the "
        "selection; Shift + click selects everything between two scenes; dragging from an empty area of the "
        "list selects several scenes.",
        "<b>Move</b>: press on a scene and drag it, use the ↑ and ↓ buttons, or right-click for Move up, Move "
        "down, Move to top and Move to bottom. The order is shared with the OBS scene list.",
        "<b>Rename</b>: F2 (Enter on macOS), or right-click → Rename.",
        "<b>Filters</b>: the filter button opens the OBS filters of the selected scene.",
        "<b>Remove</b>: press <b>Delete</b> or use the bin button; a confirmation is always shown.",
        "<b>Duplicate</b>: right-click → <b>Duplicate…</b>, give a name and choose the destinations. The copy "
        "has the same sources, placed the same way, in each checked destination that shows the original.",
    ])
    s += [P("Folders", h2)]
    s += [P("Folders keep long scene lists tidy. The folder button (or right-click → <b>New folder</b> / "
            "<b>Group into a folder</b>) creates a folder; the selected scenes, and the scenes of selected "
            "folders, go into it. Drag scenes into and out of folders; the arrow at the start of a folder opens "
            "or closes it. <b>Remove folder</b> keeps its scenes. Folders only organise the list: when a folder "
            "is selected, <b>Transition</b> and the quick transitions are disabled and a short note explains why.")]
    s += shot("The Scenes dock with a folder open.", 55, "scenes-dock.png")
    s += shot("Right-click on a scene: Duplicate… asks for the name of the copy and its destinations.", 55,
              "duplicate-scene.png")
    s += [P("When a scene does not cover a destination", h2)]
    s += [P("By default every destination stays visible. When the selected scene does not cover a destination, "
            "its Preview tile is hatched, framed in red and marked <b>Not in this scene</b>; its Program keeps "
            "showing what is live. You can instead show only the destinations of the selected scene "
            "(chapter 13).")]
    s += shot("A destination that the selected scene does not cover.", 55, "shot09.png")

    # 7 -------------------------------------------------------------
    s += [PageBreak(), P("7. Sources and editing", h1)]
    s += [P("Click a Preview tile to make it the <b>active tile</b>: the Sources dock then lists the sources of "
            "that destination for the selected scene, and a discreet green frame marks the tile. Each source shows "
            "the icon of its type, as in OBS.")]
    s += [P("Adding sources", h2)]
    s += bullets([
        "<b>+</b> in the Sources dock lists every OBS source type, plus existing sources and other scenes.",
        "Drag image or video files from your computer onto a destination tile. They are added at their "
        "original size, centred; a new video shows its first frame without playing.",
    ])
    s += [P("Frames", h2)]
    s += [P("A <b>frame</b> is an empty area of a destination where you drop files. <b>+</b> in the Sources "
            "dock → <b>Frame…</b> asks for its name, width and height (the size of the destination by default) "
            "and adds it, centred, to the active destination.")]
    s += bullets([
        "The frame is an OBS group holding an invisible, locked frame source. In the studio it shows as a "
        "dotted blue outline, even when empty; nothing of it appears on the outputs.",
        "Drop image or video files from your computer onto the frame: each one is put in the frame's group, "
        "fitted to the frame with its proportions kept and centred. Several files dropped are stacked, the "
        "last one on top.",
        "Click inside the frame to select its group, then move or resize it like any group: its contents "
        "follow. The frame size can also be changed in the properties of the frame source.",
        "With Companion, the Group Source Selector of a frame cycles through the files in it; the frame "
        "source itself is not one of the choices.",
    ])
    s += shot("The New frame dialog.", 45, "frame-dialog.png")
    s += shot("An empty frame in a Preview tile: the dotted outline is shown in the studio only.", 60,
              "frame-preview.png")
    s += [P("Source libraries", h2)]
    s += [P("A <b>source library</b> keeps the files you switch between on one destination, such as its "
            "backgrounds, in one place for all its scenes. Open it from the destination submenu: "
            "<b>Destinations → (destination) → Source libraries…</b>.")]
    s += bullets([
        "<b>New library…</b> creates it (for example Backgrounds) and puts it, as one shared group, at the "
        "bottom of every scene of the destination. Under <b>Used in scenes</b>, tick or untick the scenes. The "
        "library keeps the same place and size in all of them: move or resize it in one scene, the others "
        "follow.",
        "<b>Add files…</b> adds images or videos: each file becomes a source named after it, at its original size "
        "and centred like a dropped file, and appears at once in every scene that uses the library. The files are copied to the "
        "show folder. A new background is added in one place only. <b>Add existing source…</b> puts sources "
        "already in the show into the library, without copying them.",
        "One file is shown at a time. <b>Show in Preview</b> (or a double-click) shows it; as for every group, "
        "the change is in Preview and goes on air at the next transition.",
        "Drag the files into the order you want: it is the order of <b>Next</b> (the Companion <b>Group</b> "
        "button), whatever their order in a scene. With Companion, each file also has its own button "
        "(<b>Group: show …</b>), found by its name.",
    ])
    s += [P("Visibility, lock and folders", h2)]
    s += bullets([
        "The <b>eye</b> shows or hides a source; the <b>lock</b> stops it from being moved or resized with the "
        "mouse.",
        "The <b>folder</b> button creates a folder (an OBS group) with the selected sources in it, ready to be "
        "renamed. <b>Edit → Group selected sources</b> (Ctrl+G) and <b>Ungroup</b> (Ctrl+Shift+G) do the same "
        "from the menu.",
        "Drag sources into and out of groups, or right-click a source → <b>Move to group</b> / <b>Remove from "
        "group</b>: the source keeps its place on screen. Selecting a source inside a group edits only that "
        "source, also with the handles in the Preview.",
        "Right-click a source → <b>Crop…</b>: the whole source is shown with the cropped areas darkened. Drag "
        "the edges or corners of the frame, or drag inside it to move it, or type the values in pixels. Changes "
        "are applied live; Ctrl+Z (Cmd+Z) undoes in the dialog, <b>No crop</b> removes the crop, <b>Cancel</b> "
        "restores the previous one.",
    ])
    s += shot("The Sources dock with a group, the eye and the lock.", 50, "sources-dock.png")
    s += shot("Right-click on a source in a group: Move to group / Remove from group, Crop… and the paste "
              "shortcuts.", 70, "source-menu.png")
    s += shot("The Crop dialog: the whole source with the cropped areas darkened and the frame handles.", 75,
              "crop-dialog.png")
    s += [P("Editing with the mouse", h2)]
    s += table([
        ["Action", "How"],
        ["Move", "Drag the source. It snaps to the centre of the canvas; hold Ctrl to disable snapping."],
        ["Resize", "Drag a corner or edge handle; the aspect ratio is kept. Hold Shift to resize freely."],
        ["Crop", "Hold Alt and drag a handle, or right-click → Crop… (a preview of the whole source with "
                 "handles, and the values in pixels; Ctrl+Z undoes in the dialog)."],
        ["Nudge", "Arrow keys move the selected source by one pixel (10 with Shift)."],
        ["Several sources", "Select them in the Sources dock (Ctrl + click or Shift + click), then drag one of them "
                            "in the tile to move them together, or drag a handle of their common frame to resize "
                            "them together."],
        ["Select", "Click a source in the tile: the highest source under the cursor is selected alone, also "
                   "inside a group; clicking inside a group but next to its sources selects the group. Ctrl + "
                   "click (Cmd + click on macOS) selects the whole group. In the Sources dock, Ctrl + click and "
                   "Shift + click select several sources; a right-click in the tile on one of them keeps the "
                   "selection, so Fit, Stretch and Center apply to all."],
        ["Reorder", "Drag sources in the Sources dock, or use ↑ / ↓ and the Edit → Order commands."],
        ["Rename", "F2 (Enter on macOS), or right-click → Rename."],
    ], [30, 135])
    s += [P("Selected sources have a green outline with handles; a source that goes beyond the canvas is "
            "outlined in orange. Clicking elsewhere in the window clears the outlines. A video that is not "
            "playing keeps a frame at its real size and can be edited like any other source.")]
    s += shot("Editing a source in Preview: selection handles and centre guides.", 75, "shot10.png")
    s += shot("Several sources selected: an outline on each and handles on their common frame.", 70,
              "multi-selection.png")
    s += [P("Edit menu and shortcuts", h2)]
    s += table([
        ["Command", "Shortcut"],
        ["Undo", "Ctrl+Z"],
        ["Copy / Paste (reference)", "Ctrl+C / Ctrl+V"],
        ["Paste (duplicate): an independent copy, with its filters", "Ctrl+Alt+V (Cmd+Option+V on macOS). "
         "The right-click menu shows both paste shortcuts."],
        ["Group selected sources / Ungroup", "Ctrl+G / Ctrl+Shift+G"],
        ["Remove (with confirmation)", "Delete or Backspace"],
        ["Copy / Paste transform", "Ctrl+Shift+C / Ctrl+Shift+V"],
        ["Reset transform", "Ctrl+R"],
        ["Fit to screen (keeps the proportions) / Stretch to screen / Center to screen: on every selected "
         "source", "Ctrl+F / Ctrl+S / Ctrl+D"],
        ["Move up / down / to top / to bottom", "Ctrl+↑ / Ctrl+↓ / Ctrl+Home / Ctrl+End"],
        ["Properties, Filters", "Edit menu, double-click or right-click"],
    ], [95, 70])
    s += [P("On macOS, use Cmd instead of Ctrl. Editing shortcuts work when the Preview or the Sources dock has "
            "the focus, so they never interfere with typing in other fields.", small)]

    # 8 -------------------------------------------------------------
    s += [PageBreak(), P("8. Going live", h1)]
    s += [P("Transition", h2)]
    s += [P("Select a scene: it appears in Preview on every destination it covers. Click <b>Transition</b> to "
            "send it to Program with the transition and duration chosen in the Scene transitions dock. All "
            "destinations switch at the same moment.")]
    s += bullets([
        "A <b>locked</b> destination keeps its Program.",
        "A destination the scene does not cover keeps its Program.",
        "After the transition, the previous Program returns to Preview, as in OBS Studio Mode. The <b>⋮</b> "
        "menu next to Transition switches this on or off, and switches between all destinations and only "
        "those of the selected scene (the same settings as chapter 13).",
        "Hotkeys for <b>Transition</b>, <b>Cut</b> and opening the studio can be set in OBS Settings → Hotkeys "
        "(they start with \"Multidestination Studio\").",
    ])
    s += [P("Switching scenes in the normal OBS window only changes the default destination; the other "
            "destinations are driven from Multidestination Studio (or from Companion, chapter 12).")]
    s += [P("Overlay transition", h2)]
    s += [P("<b>Transition</b> only changes scenes. Under it, <b>Overlay transition</b> takes on air what sits "
            "over the scenes, without touching them:")]
    s += bullets([
        "the <b>graphics</b>: Program becomes exactly what is green in the Graphics dock (graphics are added "
        "and removed);",
        "the changes made in Preview to the place of a playing <b>cue media</b>: the new place fades in over "
        "the old one.",
    ])
    s += [P("It uses the transition chosen in the Scene transitions dock: its duration for a fade, at once for "
            "Cut. Locked destinations do not change.")]
    s += [P("Quick transitions", h2)]
    s += [P("Quick transitions take the Preview to Program with a given transition and duration, without "
            "changing the transition of the Scene transitions dock. The list starts empty.")]
    s += bullets([
        "<b>Add</b>: click <b>+</b> next to <b>Quick transitions</b>, set the duration at the bottom of the "
        "menu, then choose a transition type (Cut, Fade, Swipe, Slide, Stinger, Fade to Color, Luma Wipe, "
        "and the other types installed in OBS). Cut and Fade use the OBS built-in transitions; the other types open the OBS name and "
        "properties windows. The new quick transition is added under the others.",
        "<b>Overlay</b>: the first entry of the + menu, <b>Overlay transition ▸</b>, opens <b>Cut</b> and "
        "<b>Fade</b>. They make a quick transition marked “(overlay)”, such as “Fade (overlay) (500ms)”: it "
        "works like <b>Overlay transition</b> (graphics and cue media to Program, scenes untouched), with its "
        "own duration. It stays available when a scene folder is selected.",
        "<b>Use</b>: click the quick transition.",
        "<b>Edit or remove</b>: click its arrow for <b>Properties…</b>, the duration, or <b>Remove</b>.",
    ])
    s += shot("Transition and its ⋮ menu, quick transitions with the + menu open, and the T-bar.", 60,
              "quick-transitions.png")
    s += [P("T-bar", h2)]
    s += [P("The T-bar under the quick transitions makes a manual transition on every destination. Drag its "
            "handle to the end to finish the transition, or back to the start to cancel it; released in "
            "between, the transition waits there. As in OBS, Cut and Stinger are replaced by a fade for the "
            "T-bar.")]
    s += [P("Editing what is live: Modify PGM", h2)]
    s += [P("What is on air is a copy of the scene, so changes you make in Preview never reach the live output "
            "by accident. When you do need to fix something live, click <b>Modify PGM</b>: the button turns red "
            "and the Program tiles become editable with the same tools as Preview. Your changes are applied live "
            "and also saved into the scene. Click the button again to protect the Program.")]
    s += shot("Modify PGM switched on: the button is red and the Program can be edited.", 70, "modify-pgm.png")
    s += [P("Groups in Preview and Program", h2)]
    s += [P("The scene on air keeps its own copy of its groups. Showing another source of a group (the eye in "
            "the Sources dock, or the Companion group buttons) therefore changes only the Preview; your choice "
            "goes on air with the next transition. On the default destination this relies on the OBS Studio Mode "
            "setting <b>Duplicate scene</b> (on by default); without it, the OBS Program shows the scene itself "
            "and a group change is seen on air immediately.")]

    # 9 -------------------------------------------------------------
    s += [PageBreak(), P("9. Cues and graphics", h1)]
    s += [P("Both features are optional and off by default. Turn them on in <b>Configuration Settings → Cues and "
            "graphics…</b>: one switch for the Cues dock, one for the Graphics dock. A dock you turn off is "
            "hidden; what it holds stays saved with the show.")]
    s += [P("Cues", h2)]
    s += [P("A cue is a group of elements started together or one after the other, like a cue list in show "
            "control software: for example “Post 3” = scene change + click track + video, all on one GO.")]
    s += table([
        ["Element", "What it does"],
        ["Scene change", "Takes a scene on air, with its transition and duration."],
        ["Media", "Plays a video or audio file. Videos play in an <b>overlay</b> above the Program of each "
                  "destination: the scene on air stays underneath and can still be changed by hand. Audio files "
                  "have no picture."],
        ["Stop / fade", "Fades out one media of the cue, or every media."],
    ], [38, 127])
    s += [P("Creating a cue", h2)]
    s += bullets([
        "<b>+ Cue</b> in the toolbar of the Cues dock, or drop media files onto the dock (onto a cue to add them "
        "to it, onto the empty area for a new cue). <b>+ Media</b> adds files to the selected cue.",
        "Double-click a cue to open the <b>cue editor</b>: the elements on the left, the settings of the selected "
        "element on the right.",
        "<b>Start</b>: the first element starts <b>With the cue</b>; each next one <b>After previous</b> (with "
        "its pre-wait and post-wait), <b>On GO</b>, or <b>At end of</b> a chosen media (a media of the cue, or "
        "the media of a scene of the cue).",
        "<b>Fades</b>: fade in and fade out per media (picture and sound), 0.5 s by default. The length of "
        "each media is shown, to set the waits.",
        "<b>Placement</b>: select a video element in the Cues dock: each Preview shows it over the scene; move "
        "and resize it with the handles. <b>Right-click → Show in</b> chooses the destinations. Full screen by "
        "default.",
        "Double-click a media element for its OBS properties (loop…). Media appear in the Audio mixer and use the "
        "audio outputs like any source.",
    ])
    s += [P("Running a cue", h2)]
    s += bullets([
        "Click a cue: it goes to Preview. <b>Transition</b> or a quick transition runs it (its first scene uses "
        "that transition).",
        "<b>GO</b> (or the space bar) does the next thing: the next element waiting for GO, otherwise the cue in "
        "Preview, and the next cue of the list goes to Preview.",
        "<b>Pause / Play</b> pauses the running cue (its media and its waits); Play or GO resumes it.",
        "<b>Stop</b> stops the running cue and fades out its media; the scene on air stays. <b>Stop all</b> "
        "fades out every cue media.",
        "A media plays to its end (or loops) even when the next cue starts; it stops with a Stop / fade element, "
        "Stop or Stop all.",
        "While a media plays, changes made to its place in Preview go on air with <b>Overlay transition</b> "
        "(chapter 8) or at the next GO.",
        "Putting a scene on air yourself (Transition, quick transition, T-bar, OBS, Companion) stops the "
        "sequence of the running cue; its media keep playing.",
    ])
    s += [P("Graphics", h2)]
    s += [P("The Graphics dock puts graphics on air over the scenes, on every destination, without adding them "
            "scene by scene: logos, lower thirds, countdowns, videos with transparency, text, browser or Syphon "
            "sources. Graphics sit above the scenes and under the cue media, and stay on screen when the scene "
            "changes.")]
    s += bullets([
        "<b>Add</b>: <b>+</b> in the dock (a file or any OBS source type), or drop files onto the dock or onto a "
        "folder. Full screen by default on each destination (text: original size, centred).",
        "<b>Green</b> (Preview): the graphic is shown in the Previews; <b>Overlay transition</b> puts on air "
        "exactly what is green. <b>Red</b> (Program): on air at once; turning red off takes it off air.",
        "<b>Folders</b>: a graphic takes the scenes and destinations of its folder, unless it has its own "
        "(<b>right-click → Scenes and destinations…</b>). Folders have green and red too: everything in the "
        "folder at once.",
        "<b>Like sources in the Previews</b>: click a graphic to select it (handles, guides), right-click for "
        "its menu (on air, Preview, properties, filters, transform, audio output, scenes and destinations, "
        "folder, rename, remove). Click next to it to go back to the scene. Graphics are never listed in the "
        "Sources dock.",
        "<b>Videos</b>: in Preview only, they wait on their first frame (play them from Media controls); they "
        "start from the beginning when they go on air. Loop or not, per graphic. Without loop, a video leaves "
        "Program by itself at its end: cut by default, or a fade-out that ends with the video "
        "(<b>right-click → End of media</b>).",
    ])

    # 10 ------------------------------------------------------------
    s += [PageBreak(), P("10. Output blending", h1)]
    s += [P("Output blending spreads one destination across several outputs, typically two or more projectors "
            "whose images overlap on a wide screen. In the overlap, each projector fades out softly so the "
            "audience sees one seamless picture.")]
    s += [P("Creating a blended destination", h2)]
    s += steps([
        "Choose <b>Destinations → Output blending…</b>.",
        "Click <b>New output</b> for each projector and choose its <b>screen</b>.",
        "Drag each output from the list onto the <b>layout</b> (or double-click it). An output starts with the shape "
        "of its screen and cannot leave the layout.",
        "Set the <b>layout size</b>, for example 3500 × 1080 for two overlapping full-HD projectors. The outputs "
        "follow automatically. The layout size becomes the resolution of the destination.",
        "Place the outputs so that they overlap; overlaps are hatched and blended automatically.",
        "Give the destination a name (\"Destination X\" if left empty) and click <b>Save &amp; Create "
        "destination</b>.",
    ])
    s += shot("The Output blending window for a new destination: the outputs, the layout, and the output "
              "settings (size with the aspect ratio lock, position, edge blends, gamma).", 85, "shot12.png")
    s += [P("Placing outputs", h2)]
    s += [P("Outputs are moved and resized with the mouse like sources: the centre snaps (Ctrl disables it), "
            "arrow keys nudge, Delete removes an output from the layout and Ctrl+Z undoes. The <b>lock</b> between "
            "width and height keeps the aspect ratio of the output when it is resized, with the mouse or by typing "
            "a size (on by default); Shift does the opposite while dragging. Position and size can also be typed "
            "in, and the bottom-right corner is shown; Enter confirms a value without closing the window. The "
            "edge blend widths are laid out like the edges of the output: top, left and right, bottom.")]
    s += [P("Blend settings", h2)]
    s += table([
        ["Setting", "Use"],
        ["Automatic blend widths", "On: the blend zones follow the overlaps. Off: set Blend left, right, top "
                                   "and bottom by hand, in layout pixels."],
        ["Gamma", "Matches the response of the projector so the blend is even (usually 1.8 to 2.4)."],
        ["Curve", "Shape of the fade: 1 is linear, higher values are softer in the middle."],
        ["Black level", "Raises the black outside the overlaps, so the overlap does not look brighter on dark "
                        "images."],
        ["Corner pin", "Moves each corner of the output, in output pixels, to correct keystone. Reset corners "
                       "restores them."],
        ["Test pattern", "Replaces the picture on the outputs, through the blends: <b>Grid</b> (100 px grid and "
                         "centre cross), <b>Outline</b> (red edge of the destination, diagonals, circle, 100 px "
                         "ticks), <b>Colour per output</b> (one colour per projector), <b>White</b>, <b>Grey 50 %</b>, "
                         "<b>Black</b>, <b>Ramp and steps</b>, <b>Colour bars</b>."],
        ["Import / Export blending…", "Saves the whole blending to a .mdsblend file (layout size, outputs, blends, "
                                      "gamma, corner pin, test pattern), or loads one into this window to prepare it on "
                                      "another computer. A screen is kept only if it exists with the same resolution; "
                                      "Ctrl+Z undoes the import."],
    ], [42, 123])
    s += [P("Adjusting live and saving", h2)]
    s += [P("For an existing blended destination, open <b>Output blending…</b> from its submenu or from its "
            "Settings. <b>Open outputs</b> shows every output full screen on its projector, and every change "
            "appears there immediately. <b>Save changes</b> stores the settings (the button greys out once "
            "saved). If you <b>Close</b> with unsaved changes, you are asked whether to <b>Save changes</b> or "
            "<b>Discard changes</b>; discarding returns the projectors to the saved settings.")]
    s += shot("Two projectors showing the test pattern, aligned and blended.", 70, "shot13.jpg")
    s += callout("Start with <b>Outline</b>: bring every edge of the destination onto the screen with the corner "
                 "pin, and keep the circle round. <b>Colour per output</b> shows what each projector covers; set "
                 "the overlap. Then even out the blends on <b>White</b> and <b>Grey 50 %</b> (gamma, curve), set "
                 "the black level on <b>Black</b>, and compare the projectors on the ramp and the colour bars.")

    # 11 ------------------------------------------------------------
    s += [PageBreak(), P("11. Audio and media", h1)]
    s += [P("The <b>Audio mixer</b> dock shows a strip per audio source with a level meter, a fader, a mute "
            "button and a monitoring menu (Monitor off, Monitor only, Monitor and output). It lists the active "
            "audio sources and those of the selected scene; <b>View all</b> shows every audio source. "
            "<b>Configuration Settings → Audio routing…</b> sends sources to other audio outputs (device, "
            "channels, mono, pan).")]
    s += [P("The <b>Media controls</b> dock lists every media source (video or audio file) that is playing or "
            "paused, without selecting it: media of the scenes, of the cues and of the graphics, each tagged "
            "with its scene, “cue” or “graphic”. Each row has restart, play / pause, stop, a position bar, the "
            "elapsed / total time and a large <b>time-left countdown</b>: amber in the last 10 seconds, red in "
            "the last 5, grey when paused. Images, web pages and texts are not listed.")]

    # 12 ------------------------------------------------------------
    s += [PageBreak(), P("12. Companion and Stream Deck", h1)]
    s += [P("Multidestination Studio comes with a version of Bitfocus Companion's <b>OBS Studio</b> module, "
            "<b>obs-studio-4.0.0-multidestination.5.tgz</b>, attached to every release. It is the full OBS "
            "Studio module plus a <b>Multidestination Studio</b> preset section, so a Stream Deck can drive the "
            "studio.")]
    s += [P("Installing the module", h2)]
    s += steps([
        "In OBS: <b>Tools → WebSocket Server Settings</b>, tick <b>Enable WebSocket server</b>, and note the "
        "port, the IP address and the password (<b>Show Connect Info</b>).",
        "Download <b>obs-studio-4.0.0-multidestination.5.tgz</b> from the release. Do not unzip or rename it.",
        "In Companion: <b>Modules → Import module package</b>, and choose the file. It is added as one more "
        "version of the OBS Studio module, named <b>4.0.0-multidestination.5</b>.",
        "In <b>Connections</b>, add an OBS Studio connection with this version, or, if you already have one, "
        "<b>change its module version</b> to <b>4.0.0-multidestination.5</b>. Importing the module does not do "
        "this for you. Enter the address, port and password. The connection turns green.",
        "In <b>Buttons → Presets → OBS</b>, open <b>Multidestination Studio</b> and drag the buttons onto your "
        "pages. Buttons placed with an older version keep their old look: drag the presets again.",
    ])
    s += [P("The buttons", h2)]
    s += [P("Buttons show a name alone (scene, cue, transition, graphic or source), without a title line. Scene "
            "buttons are told apart by their text colour: green for Preview, red for Program.")]
    s += table([
        ["Preset", "What it does", "Colour"],
        ["Scene to Preview", "Shows the scene in the studio Preview (one button per scene)",
         "Green background in Preview"],
        ["Scene to Program", "Puts the scene on air on every unlocked destination it covers",
         "Red background on air"],
        ["Transition", "Takes the Preview to Program with the current transition", "—"],
        ["Overlay Transition", "Graphics and cue media changes on air, scenes untouched (chapter 8)", "—"],
        ["Transition With", "Takes the Preview with that transition (one button per OBS transition)", "—"],
        ["After a Transition", "Toggles “the previous Program returns to Preview”", "Blue when on"],
        ["Destinations Shown", "Toggles all destinations / only those of the selected scene", "Blue when on"],
        ["Cue to Preview", "Shows the cue in Preview; Transition then runs it", "Dark blue in Preview, red "
                                                                               "while running"],
        ["GO, Pause / Play, Stop, Stop all", "Like the buttons of the Cues dock", "Amber while paused"],
        ["Running Cue Status", "Running cue and the time of its media; “No cue running” when idle",
         "Red while a cue runs"],
        ["Group", "One per source group: the source shown and its position (2 / 4); each press shows the next "
                  "one, in Preview only", "—"],
        ["Group: show …", "One per source of each group: shows it and hides the others", "Green while shown"],
        ["Graphics to Preview / Program", "One per graphic and per folder: green or red on / off",
         "Green / red background"],
    ], [38, 82, 45])
    s += [P("The buttons follow the studio live, and new scenes, transitions, cues, groups and graphics appear in "
            "the presets by themselves. The same features exist as actions and feedbacks named "
            "<b>Multidestination Studio - …</b>. The plugin also answers obs-websocket vendor requests (vendor "
            "<b>multidestination-studio</b>) for other control software. The full guide is in the project "
            "repository (docs/companion-module.md).")]
    s += callout("An existing OBS connection keeps its version after the import: you must switch it to "
                 "4.0.0-multidestination.5 yourself, on every computer running Companion. In <b>Modules → OBS "
                 "Studio</b>, the plug icon shows the version in use. Keep the connection on this version: an "
                 "official version removes the Multidestination Studio buttons.", "Important")

    # 13 ------------------------------------------------------------
    s += [PageBreak(), P("13. Configuration Settings", h1)]
    s += [P("These settings apply to all your scene collections.")]
    s += table([
        ["Setting", "Choices"],
        ["After a transition…", "<b>The previous Program returns to Preview</b> (recommended, default), or "
                                "<b>The scene sent live stays in Preview</b>."],
        ["Destinations shown…", "<b>All destinations, all the time</b> (recommended, default), or <b>Only the "
                                "destinations of the selected scene</b>."],
        ["Cues and graphics…", "One switch for the Cues dock, one for the Graphics dock (both off by default; "
                               "chapter 9)."],
        ["Startup Settings…", "<b>Launch Multidestination Studio on startup</b> and <b>Open every destination on "
                              "its output screen at startup</b> (both off by default)."],
        ["Default destination configuration…", "A destination configuration file (chapter 5) that every new "
                                                "show starts with. <b>None</b> turns it off."],
        ["Language…", "Same as OBS, English, Français or Norsk (Bokmål). Takes effect when OBS restarts."],
        ["Appearance…", "<b>Follow the OBS theme</b> (default) or <b>Plugin colours</b>."],
        ["Clock…", "Show the clock, format (as the computer, 24 hours, 12 hours), time zone (as the computer or "
                   "chosen), seconds, size 50–200 %. Changes apply at once; Cancel goes back."],
        ["Countdowns…", "Show the countdowns of the media on air, size 50–200 %."],
        ["Audio routing…", "Audio outputs of the sources (device, channels, mono, pan)."],
    ], [42, 123])

    # 14 ------------------------------------------------------------
    s += [PageBreak(), P("14. MDS Simulator", h1)]
    s += [P("The <b>MDS Simulator</b> shows your room on one screen: each <b>layer</b> shows one destination "
            "live, already blended if it is a blended destination. Use it to practise at home without the real "
            "screens, or to prepare a show and see how it will look in the room. Open it with "
            "<b>Destinations → MDS Simulator…</b>.")]
    s += bullets([
        "<b>Add layer</b>: give it a name and choose its destination. A layer of a blended destination shows "
        "all its outputs at their place in the output blending layout; their overlaps add up as on the real "
        "projectors.",
        "The room is the <b>layout</b>: 1920 × 1080 by default, on a grid of 120. Drag a layer to move it. Drag one "
        "of its eight handles (corners and middle of each side) to resize it: the proportions of the "
        "destination are kept, the opposite corner or side stays in place, and a wide destination (for example "
        "2000×700) is scaled down to fit.",
        "<b>Layout size</b>: drag the blue handles outside the room (right side, bottom, corner; width and "
        "height are free), or click <b>Layout size…</b> to type width × height, for example 1920 × 600 for a "
        "low, wide room. Layers keep their size; a layer that would stick out is moved just enough to stay "
        "inside. The size is saved with the show and in .mdslayout files.",
        "Double-click a layer (or right-click → <b>Edit…</b>) to type its <b>Size</b> and <b>Position</b> in "
        "the room grid. The height follows the width: give several layers the same width to make them exactly "
        "the same size.",
        "Right-click a layer to change its destination, edit it, <b>Duplicate</b> it (the same destination shown "
        "twice) or remove it.",
        "<b>Show on screen</b> opens the live view in its own window, covering the screen you choose: each "
        "layer shows only its image with a thin outline (no header, no handles) and is locked. The layout "
        "keeps its proportions, centered on a neutral grey background. The Simulator "
        "window stays open to set the layers up; <b>Close live view</b> there, or <b>Esc</b> in the live view, "
        "closes it. It also closes if its screen is unplugged.",
        "The layout is saved with the show, and goes with it in Export show. <b>Export layout…</b> and "
        "<b>Import layout…</b> save or load the layout alone (.mdslayout); on import, layers are matched to the "
        "destinations of the show by name.",
    ])
    s += shot("The MDS Simulator with a blended destination and two screens.", 80, "simulator.png")

    s += [PageBreak(), P("15. Saving, shortcuts and troubleshooting", h1)]
    s += [P("What is saved, and where", h2)]
    s += bullets([
        "Destinations, their scenes and layouts, scene folders, cues, quick transitions, output blending and the "
        "dock arrangement, and the MDS Simulator layout are saved in the OBS <b>scene collection</b>. Switching "
        "collection switches all of them. Media files are in the show folder (below).",
        "Configuration Settings are saved in your OBS user settings and apply to every collection.",
    ])
    s += [P("Shows", h2)]
    s += [P("A <b>show</b> is an OBS scene collection with everything Multidestination Studio keeps in it. "
            "The <b>Show</b> menu manages them without going through the OBS window:")]
    s += table([
        ["Command", "What it does"],
        ["New show…", "Asks for a name and creates a new, empty scene collection, which becomes the loaded show. "
                      "Set up its destinations and scenes as usual."],
        ["Save show", "Saves the current state in the loaded show."],
        ["Save show as…", "Saves the current state as a new show (OBS asks for its name) and loads it. The "
                          "previous show stays as it was last saved."],
        ["Load show", "Lists the shows; the loaded one is checked. Choosing another one loads it."],
        ["Rename show…", "Renames the loaded show (OBS asks for the name); its show folder follows."],
        ["Delete show…", "Deletes the loaded show after a confirmation, and loads another one. Its show folder "
                         "(media files) can go to the trash too. The last show cannot be deleted."],
        ["Export show…", "Saves the show in one <b>.mdsshow</b> file: the scene collection with its "
                         "destinations, cues and Simulator layout, and every media file it uses."],
        ["Import show…", "Adds a show from a .mdsshow file and loads it; its media files go to its show "
                         "folder."],
        ["Import show folder…", "Adds a show from a show folder copied from another computer (see below) and "
                                "loads it."],
        ["Import into this show…", "Replaces the content of the loaded show (scenes, destinations, cues, "
                                    "Simulator layout) with another show of this computer, a .mdsshow file or "
                                    "a show folder, and keeps its name. The media files are copied to its "
                                    "folder. Use it to start a new show from an existing one."],
        ["Open show folder", "Opens the folder of the loaded show in the file manager."],
    ], [38, 127])
    s += [P("A plain OBS scene collection (from OBS or another program) is imported or exported with the OBS "
            "<b>Scene Collection</b> menu; it then appears in <b>Load show</b>.")]
    s += [P("Autosave and backups", h2)]
    s += [P("Every 5 minutes, if something has changed, a dated backup copy of the show (.mdsshow) is written "
            "to the <b>Autosave</b> subfolder of the show folder. It does not contain the media: it uses the "
            "files of the Media folder. When the list of media changes, a complete copy (media included) is also "
            "written, in the background. The saved show is never touched. The last 10 copies and the last 2 "
            "complete copies are kept.")]
    s += bullets([
        "<b>Show → Backups</b> lists the copies, newest first (complete ones are marked). Choosing one imports it "
        "as a new show named “&lt;show&gt; (date time)”: the open show is not touched.",
        "<b>Show → Backups → Autosave…</b> turns autosave off or changes its interval (1–60 minutes); "
        "<b>Open the Autosave folder</b> opens the folder.",
        "The three show imports of the table above are in <b>Show → Import…</b>.",
    ])
    s += [P("The show folder", h2)]
    s += [P("Each show has a folder in <b>Documents/Multidestination Studio/&lt;show&gt;</b>. Every media file "
            "you add to the show (dropped in the studio, chosen in the properties of a source, a stinger) is "
            "copied into its <b>Media</b> subfolder and used from there, so that the folder holds everything the "
            "show needs. <b>Save show</b> also removes from the folder the media files the show no longer uses, "
            "and writes <b>show.json</b>. To prepare a show at home and play it in the venue, copy the whole "
            "folder and use <b>Import show folder…</b> on the other computer.")]
    s += bullets([
        "Local web pages (Browser source) are not copied, because they often need files next to them.",
        "The first <b>Save show</b> of a show made with an earlier version copies all its media files into the "
        "folder: it can take a while for large videos.",
    ])
    s += shot("The Show menu.", 45, "show-menu.png")
    s += [P("When the show has changed, Multidestination Studio asks whether to save it in two cases only: when "
            "you quit OBS, and before New show or Load show. Closing the studio never asks: you can leave it and "
            "come back to it, the changes are still there. <b>Save</b> saves into the loaded show, <b>Don’t "
            "save</b> keeps the show as it was last saved, <b>Cancel</b> goes back (OBS stays open). What is on "
            "air (Preview and Program scenes) does not count as a change.")]
    s += bullets([
        "When quitting OBS, the question says that changes were made in Multidestination Studio. With <b>Don’t "
        "save</b>, the changes are lost, in the OBS scene collection of the show as well: the show is the scene "
        "collection.",
        "Without Multidestination Studio, or when the show has not changed, OBS quits without asking, as usual.",
        "OBS itself keeps saving the scene collection while you work. With <b>Don’t save</b> before loading "
        "another show, Multidestination Studio puts the show file back as it was last saved right away.",
        "Switching collection from the OBS <b>Scene Collection</b> menu keeps the OBS behaviour: the changes are "
        "saved without asking. If OBS stops unexpectedly, the latest changes are in the show.",
    ])
    s += [P("Shortcuts at a glance", h2)]
    s += table([
        ["Key", "Action"],
        ["F11", "Full screen on / off"],
        ["Esc", "Leave the studio; in a projection window (after clicking it), close the projection; in the "
                "MDS Simulator live view, back to the window"],
        ["Delete", "Remove the selected scenes or sources (with confirmation)"],
        ["F2 (Enter on macOS)", "Rename the selected scene, folder, source or group"],
        ["Ctrl+Z", "Undo"],
        ["Space", "GO: next scene of a cue waiting for GO, or launch the cue in Preview (Cues on)"],
        ["Ctrl+G / Ctrl+Shift+G", "Group selected sources / Ungroup"],
        ["Arrow keys", "Nudge the selected source or output"],
        ["Shift (while resizing)", "A source: free aspect ratio. An output: the opposite of its aspect lock"],
        ["Ctrl+click (Cmd+click) in Preview", "Select the whole group"],
        ["Ctrl (while moving)", "Disable centre snapping"],
        ["Alt (on a handle)", "Crop"],
    ], [45, 120])
    s += [P("Troubleshooting", h2)]
    s += table([
        ["Problem", "What to check"],
        ["The button does not appear in OBS", "Check that OBS is 31.1 or later and reinstall with OBS closed. In "
                                              "OBS, Help → Log Files → View Current Log should contain lines "
                                              "starting with [multidestination-studio]."],
        ["Windows blocks the installer", "The installer is not code-signed. In SmartScreen choose More info → "
                                         "Run anyway; in Defender, allow the file from the protection history."],
        ["The studio was minimized", "Click its entry in the taskbar (the Dock on macOS)."],
        ["A destination stays empty", "Check that the selected scene covers it and that it is not locked."],
        ["Transition is greyed out", "A scene folder is selected: select a scene."],
        ["A group change is not on air", "By design it goes on air with the next transition (chapter 8)."],
        ["Open fullscreen is greyed out", "Choose an output screen in the destination Settings, and check that "
                                          "the screen is connected."],
        ["No Multidestination Studio section in Companion", "Most often the OBS connection still uses the "
                                                            "official version: set its module version to "
                                                            "4.0.0-multidestination.5. Then check that it is green "
                                                            "and that OBS runs with the plugin."],
        ["Companion refuses the module", "Import the .tgz file itself (not a .zip); update Companion."],
        ["The interface is in the wrong language", "Configuration Settings → Language, then restart OBS."],
    ], [52, 113])
    return s
