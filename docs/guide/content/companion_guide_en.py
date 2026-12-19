"""Multidestination Studio - Companion Module Guide, English."""
from guide_kit import *  # noqa: F401,F403

TITLE = "Companion Module Guide"


def content():
    s = []
    s += [P("Companion Module Guide", h1)]
    s += [P("How to control Multidestination Studio from Bitfocus Companion and a Stream Deck: what the module "
            "is, what it adds to the usual OBS buttons, and how to install it.")]
    s += callout("The Multidestination Studio module is not a new, separate module. It is one more version of the "
                 "<b>OBS Studio</b> module you already use in Companion, named <b>4.0.0-multidestination.5</b>: the "
                 "complete official module, plus a Multidestination Studio section. You import it once, then switch "
                 "your OBS connection to this version.", "In short")

    s += [P("What it adds to the official OBS Studio module", h2)]
    s += [P("The official module controls OBS itself: its one Preview and Program, the stream, the recording, "
            "sources and audio. It knows nothing about destinations, so it cannot switch the other screens of "
            "Multidestination Studio. This version keeps all of that, unchanged, and adds:")]
    s += table([
        ["Feature", "Official OBS Studio module", "With Multidestination Studio"],
        ["Scenes", "Switch the OBS canvas only", "<b>Scene to Preview</b> and <b>Scene to Program</b> on every "
                                                 "destination the scene covers, locked screens left alone"],
        ["Transitions", "OBS Studio Mode transition", "<b>Transition</b>, <b>Overlay Transition</b> and "
                                                      "<b>Transition With</b> (one per OBS transition) for the whole "
                                                      "studio"],
        ["Studio settings", "—", "<b>After a Transition</b> and <b>Destinations Shown</b>, as toggles"],
        ["Cues", "—", "<b>Cue to Preview</b>, <b>GO</b>, <b>Pause / Play</b>, <b>Stop</b>, <b>Stop All</b>, "
                      "<b>Running Cue Status</b> (cue and media time)"],
        ["Graphics", "—", "<b>Graphics to Preview</b> and <b>Graphics to Program</b>, one button per graphic "
                          "and per folder"],
        ["Source groups", "—", "<b>Group</b> (each press shows the next source, with its position such as "
                               "2 / 4) and <b>Group: show …</b> (one "
                               "per source), changed in Preview, on air at the next transition"],
        ["Source libraries", "—", "One button per file of a library (such as backgrounds), found by name; "
                                  "<b>Group</b> follows the order set in the library"],
        ["Buttons", "OBS Preview / Program", "A name only, no title line; green in Preview and red on air, "
                                             "following the studio live"],
        ["Your own buttons", "OBS actions and variables", "Actions and feedbacks named <b>Multidestination Studio "
                                                          "- …</b>, and variables such as "
                                                          "$(obs:mds_program_scene)"],
        ["Recording, streaming, audio, media", "Yes", "Yes, exactly as in the official module"],
    ], [33, 52, 80])
    s += [P("New scenes, transitions, cues, groups and graphics appear in the presets by themselves. Without the plugin running in "
            "OBS, the module behaves exactly like the official one.", small)]

    s += [P("What you need", h2)]
    s += bullets([
        "OBS Studio 31.1 or later, with Multidestination Studio installed.",
        "An up-to-date Bitfocus Companion (the module is based on version 4.0.0 of the OBS Studio module).",
        "The file <b>obs-studio-4.0.0-multidestination.5.tgz</b>, in the Assets of the Multidestination Studio "
        "release on GitHub. Do not unzip or rename it.",
        "Companion and OBS on the same computer, or on two computers that reach each other on the network.",
    ])

    s += [P("Installation", h2)]
    s += steps([
        "<b>Turn on the OBS WebSocket server.</b> In OBS: Tools → WebSocket Server Settings, tick Enable "
        "WebSocket server. Note the port (4455 by default), then Show Connect Info for the IP address and "
        "password.",
        "<b>Import the module.</b> In the Companion web interface: Modules → <b>Import module package</b>, and "
        "choose the .tgz file. It appears as version <b>4.0.0-multidestination.5</b> of the OBS Studio module, "
        "next to the official versions.",
        "<b>Switch your OBS connection to this version.</b> In Connections, open your OBS Studio connection and "
        "change its module version to <b>4.0.0-multidestination.5</b>; your existing buttons keep working. "
        "Without a connection yet: Add connection → OBS Studio, choose this version, enter address, port and "
        "password.",
        "<b>Check the connection.</b> It turns green when Companion reaches OBS. In Modules → OBS Studio, the "
        "plug icon must be on 4.0.0-multidestination.5.",
        "<b>Add the buttons.</b> Buttons → Presets → OBS → <b>Multidestination Studio</b>, and drag the buttons "
        "onto your pages. The section shows while OBS runs with the plugin and the connection is green.",
    ])
    s += callout("Importing the module does not change your connections: a connection keeps the official "
                 "version until you switch it (step 3). This is the most common reason why the Multidestination "
                 "Studio buttons are missing. Do it on every computer that runs Companion.", "Important")
    s += shot("The OBS Studio connection in Companion, with Module Version set to 4.0.0-multidestination.5.", 42,
              "companion-module.png")
    s += shot("The Multidestination Studio presets.", 52, "companion-presets.png")
    s += [P("The cue and graphics presets show only when they are turned on in the studio (Configuration "
            "Settings → Cues and graphics…). Groups with the same name in several scenes or destinations share one button.",
            small)]
    s += shot("Group buttons and the Running Cue Status button on a page.", 34, "companion-groups.png")

    s += [P("Updating", h2)]
    s += bullets([
        "<b>New Multidestination Studio module:</b> import the new .tgz and select its version in your "
        "connection. The old version can then be deleted in Modules → OBS Studio. Buttons placed with an "
        "older version keep their old look: drag the presets again.",
        "<b>Official OBS Studio module updates:</b> stay on the Multidestination Studio version. On an official "
        "version, the Multidestination Studio buttons stop working.",
    ])

    s += [P("Troubleshooting", h2)]
    s += table([
        ["Problem", "What to do"],
        ["Companion refuses the file", "Import the .tgz file itself, not a .zip or an unpacked folder. Update "
                                       "Companion and try again."],
        ["No Multidestination Studio section", "Set the connection's module version to "
                                               "4.0.0-multidestination.5. Check that it is green and that OBS runs "
                                               "with the plugin. Then restart OBS, and disable and re-enable the "
                                               "connection."],
        ["A button does nothing", "The scene, transition, cue or graphic was renamed or removed: drag the preset again."],
    ], [48, 117])

    s += [P("How it works", h2)]
    s += [P("When the connection starts, the module asks OBS, through obs-websocket, whether the "
            "Multidestination Studio plugin is there (vendor <b>multidestination-studio</b>). If it answers, the "
            "module builds one button per scene, transition, cue, group and graphic. Each press sends a request to the plugin, and "
            "the plugin reports every change so the colours stay up to date. More details: "
            "docs/companion-module.md in the project repository.")]
    return s
