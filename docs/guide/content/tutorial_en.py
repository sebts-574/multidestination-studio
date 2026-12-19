"""Multidestination Studio - Tutorial, English."""
from guide_kit import *  # noqa: F401,F403

TITLE = "Tutorial"


def check(text):
    return callout(text, "Check")


def content():
    s = []
    s += [P("Tutorial", h1)]
    s += [P("Learn by doing: in about 30 minutes you build a small show with two destinations, three scenes and "
            "a cue, then try it in the MDS Simulator. No extra screen is needed. Have one image and one short "
            "video at hand.")]

    s += [P("1 · Start a show", h2)]
    s += steps([
        "In OBS, click <b>Multidestination Studio</b> in the Controls dock.",
        "<b>Show → New show…</b>, name it <b>Practice</b>, then choose <b>Start from blank</b>.",
    ])
    s += check("The studio title shows Practice. Preview (left) and Program (right) each show one tile: "
               "Default (OBS).")

    s += [P("2 · Add a destination", h2)]
    s += steps([
        "<b>Destinations → New destination…</b>",
        "Name <b>Screen</b>, resolution 1920 × 1080, no output screen for now. Click <b>Create</b>.",
    ])
    s += check("Two tiles in each column: Default (OBS) and Screen.")

    s += [P("3 · Create three scenes", h2)]
    s += steps([
        "<b>+</b> in the Scenes dock: <b>Welcome</b>, both destinations ticked.",
        "Again: <b>Speaker</b>, both destinations ticked.",
        "Again: <b>Video</b>, only <b>Screen</b> ticked.",
    ])
    s += check("Select Video: the Default (OBS) tile in Preview is hatched and marked Not in this scene.")

    s += [P("4 · Give each screen its own picture", h2)]
    s += steps([
        "Select <b>Welcome</b>. Click the Screen tile and drop your image on it. Click the Default (OBS) tile and "
        "add a Text source with <b>+</b> in the Sources dock.",
        "Select <b>Speaker</b> and add a camera or another image, placed differently on each tile.",
        "Select <b>Video</b> and drop your video on the Screen tile.",
    ])
    s += check("The same scene shows a different layout on each destination. The Sources dock lists the sources "
               "of the tile you clicked last.")

    s += [P("5 · Go live", h2)]
    s += steps([
        "Select <b>Welcome</b> and click <b>Transition</b>.",
        "Click <b>+</b> next to Quick transitions, set 500 ms, choose <b>Fade</b>. Select <b>Speaker</b> and click "
        "the new quick transition.",
        "Select <b>Welcome</b> again and drag the <b>T-bar</b> slowly to the end.",
    ])
    s += check("Both destinations switch together. After each take, the previous Program returns to Preview.")

    s += [P("6 · Protect and fix live", h2)]
    s += steps([
        "Click <b>Lock</b> on the Default (OBS) Preview tile, select <b>Speaker</b>, click <b>Transition</b>: "
        "only Screen changes. Unlock.",
        "Click <b>Modify PGM</b> (it turns red), move something in a Program tile, then click it again.",
    ])
    s += check("A locked destination and a destination the scene does not cover keep their Program.")

    s += [P("7 · Run a cue with the space bar", h2)]
    s += steps([
        "<b>Configuration Settings → Cues and graphics…</b>, turn on Cues. The Cues dock appears.",
        "<b>+ Cue</b> in the Cues dock, name it <b>Intro</b>. With <b>+ Scene</b>: <b>Welcome</b>, then "
        "<b>Video</b> (Start <b>After previous</b>, Post-wait 3 s), then <b>Speaker</b> (Start <b>On GO</b>). "
        "<b>Save</b>.",
        "Click <b>Intro</b> so it is in Preview, then press <b>Space</b>. When the cue waits, press <b>Space</b> "
        "again.",
    ])
    s += check("The running scene is marked ▶ with its countdown; the cue shows that it waits for GO.")

    s += [P("8 · See the room in the MDS Simulator", h2)]
    s += steps([
        "<b>Destinations → MDS Simulator…</b>, then <b>Add layer</b> for Default (OBS) and for Screen.",
        "Drag the layers into place; resize them with the handles.",
        "Double-click each layer and type the same <b>Size</b> width: they become exactly the same size.",
        "<b>Show on screen</b>, choose a screen. Press <b>Esc</b> to come back.",
    ])
    s += check("The layers show the Program of each destination live. On screen they are locked: no header, no "
               "handles.")

    s += [P("9 · Save and take it with you", h2)]
    s += steps([
        "<b>Show → Save show</b>.",
        "<b>Show → Open show folder</b>: your media files are in its Media folder.",
        "<b>Show → Export show…</b> makes one .mdsshow file; <b>Import show…</b> opens it on another computer.",
    ])
    s += check("Quit OBS after a small change: one question asks whether to save the changes made in "
               "Multidestination Studio.")

    s += [P("Next", h2)]
    s += bullets([
        "Real screens: in a destination <b>Settings…</b>, choose its output screen, then <b>Open fullscreen</b>.",
        "Projectors: <b>Output blending</b> (User Guide, chapter 10).",
        "Stream Deck: the Companion module (User Guide, chapter 12).",
        "Clean up: <b>Show → Delete show…</b> removes the Practice show.",
    ])
    return s
