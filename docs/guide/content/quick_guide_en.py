"""Multidestination Studio - Quick Guide, English."""
from guide_kit import *  # noqa: F401,F403

TITLE = "Quick Guide"


def content():
    s = []
    s += [P("Quick Guide", h1)]
    s += [P("The essentials to run Multidestination Studio. Everything else is in the User Guide.")]

    s += [P("Three ideas", h2)]
    s += table([
        ["Idea", "In short"],
        ["Destination", "One output: a screen, an LED wall, blended projectors. The <b>Default (OBS)</b> "
                        "destination is the OBS canvas you stream and record."],
        ["Scene", "Shared by all destinations. A scene <b>covers</b> some of them, each with its own layout."],
        ["Preview → Program", "Prepare in Preview, press <b>Transition</b>: every destination the scene covers "
                              "goes live at the same moment. The others keep their Program."],
    ], [38, 127])

    s += [P("Open and leave", h2)]
    s += bullets([
        "Open: the <b>Multidestination Studio</b> button in the OBS Controls dock (or the Tools menu).",
        "<b>F11</b>: full screen on / off. <b>Esc</b> or <b>File → Exit Multidestination Studio</b>: leave.",
        "Leaving the studio never asks anything: your work is still there when you come back.",
    ])

    s += [P("Build a show", h2)]
    s += steps([
        "<b>Show → New show…</b>: name it, then start from blank or from a destination configuration.",
        "<b>Destinations → New destination…</b>: name, resolution, output screen. One per screen.",
        "<b>+</b> in the Scenes dock: name the scene and tick the destinations it covers.",
        "Click a Preview tile, then add sources with <b>+</b> in the Sources dock, or drop image and video files "
        "on the tile. <b>+ → Frame…</b> makes an area to drop files into.",
        "In each destination submenu: <b>Open fullscreen</b> sends its Program to its screen.",
        "<b>Show → Save show</b>.",
    ])

    s += [P("Go live", h2)]
    s += table([
        ["Control", "What it does"],
        ["Transition", "Preview to Program, with the transition of the Scene transitions dock."],
        ["Quick transitions", "The same with a fixed transition and duration. Add them with <b>+</b>."],
        ["T-bar", "A manual transition: drag to the end to finish, back to cancel."],
        ["Lock", "On a Preview tile: this destination keeps its Program."],
        ["Modify PGM", "Red: you edit what is on air. Click again to protect the Program."],
        ["Enlarge", "Shows one destination large for precise placement. <b>Show all</b> comes back."],
    ], [38, 127])

    s += [P("Cues and GO", h2)]
    s += bullets([
        "Turn on: <b>Configuration Settings → Cues and graphics…</b>.",
        "<b>+ Cue</b> in the Cues dock: list scenes, media and stops / fades, with waits and fades.",
        "After the first, each element starts <b>After previous</b>, <b>On GO</b> or <b>At end of</b> a media.",
        "<b>Space</b> = GO: next element waiting for GO, or launch the cue in Preview and put the next one in "
        "Preview. <b>Stop</b> fades out the cue's media; the scene on air stays.",
        "Graphics: <b>+</b> in the Graphics dock, green = Preview, red = on air; <b>Overlay transition</b> "
        "puts the green ones on air.",
    ])

    s += [P("Projectors", h2)]
    s += [P("<b>Destinations → Output blending…</b>: one output per projector, drag them onto the layout so they "
            "overlap, set the layout size. Align with the <b>Test pattern</b> (Outline, Colour per output…), then gamma and black level.")]

    s += [P("Shows and files", h2)]
    s += bullets([
        "A show = an OBS scene collection with everything the studio keeps in it.",
        "Its media files are copied to <b>Documents/Multidestination Studio/&lt;show&gt;</b>.",
        "<b>Export show…</b> makes one .mdsshow file with all the media: <b>Import show…</b> on another computer.",
        "<b>Rename show…</b>, <b>Delete show…</b> (its folder can go to the trash).",
        "<b>Import into this show…</b> copies another show into the loaded one: start a new show from an "
        "existing one.",
        "<b>Configuration Settings → Default destination configuration…</b>: every new show starts with it.",
        "Unsaved changes: you are asked once, when you quit OBS (and before New show or Load show).",
    ])

    s += [P("MDS Simulator", h2)]
    s += [P("<b>Destinations → MDS Simulator…</b>: your room on one screen, one <b>layer</b> per destination, live. "
            "Place the layers in the window (handles, or type size and position). <b>Show on screen</b> opens the "
            "locked live view in its own window; <b>Close live view</b> or <b>Esc</b> closes it.")]

    s += [P("Source libraries", h2)]
    s += [P("<b>Destinations → (destination) → Source libraries…</b>: one shared set of files per destination, "
            "such as backgrounds, in every scene you tick. Add a file once, show one at a time in Preview, and "
            "drag them into the order of Next. On a Stream Deck: one button per file.")]

    s += [P("Keys", h2)]
    s += table([
        ["Key", "Action"],
        ["Space", "GO (cues)"],
        ["F11", "Full screen on / off"],
        ["Esc", "Leave the studio, close a clicked projection, leave the Simulator live view"],
        ["Delete", "Remove the selection (with confirmation)"],
        ["F2 (Enter on macOS)", "Rename"],
        ["Ctrl+Z (Cmd+Z)", "Undo"],
        ["Arrow keys", "Nudge the selected source"],
    ], [45, 120])
    return s
