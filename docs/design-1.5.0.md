# 1.5.0 — Cues dock rework (media playback / "avvikling")

Validated decisions (Dec 17, 2026). Anything not listed here is asked before coding.

1. **Compatibility**: existing cues become "Scene change" elements automatically; saved shows keep working.
2. **A cue is the group** (e.g. "Post 3") and holds its elements. No nested groups.
3. **Start of each element**: on GO, with the previous one, after a delay, or when the previous media ends.
4. **Media lifetime**: a media plays to its end (or loops) even when the next cue starts. Stopped by a "Stop / Fade" element or by "Stop all".
5. **Files**: a file dropped into a cue becomes a media owned by the cue, not listed in Sources.
6. **Placement**: selecting a media element in the Cues dock shows each destination's overlay in its Preview, over the scene; size and position are set with the handles, per destination. Deselecting returns the Preview to normal.
7. **Fades**: fade in and fade out per media element, 0.5 s by default.
8. **Audio**: media sound goes through the 1.4.6 audio routing (outputs, mono, pan) and appears in the plugin's Audio mixer (probably not in OBS's own mixer, since these media are in no scene).
9. **Companion**: keeps GO, Stop, Fade; adds "Stop all" (new Companion module).
10. **Work method**: everything implemented first, then a single test build for in-depth testing, then the 1.5.0 release.
11. **Properties**: double-clicking a media element opens its OBS properties (loop, etc.), as for a source.

Overlay: one hidden overlay per destination, the size of the destination's program, transparent except where elements are placed, drawn above the program.

Second round (validated the same day):

12. **Stop / Fade element**: targets one chosen media element, or all media.
13. **Existing Stop button** keeps its fade to black of the program and does not touch media. **Stop all** stops the running cue and fades out every media, without touching the scene on air.
14. **Default placement**: a video dropped into a cue is shown full screen (aspect ratio kept) in every destination; it can then be resized, or unchecked for destinations where it must not appear.
15. **Audio files** (click, playback) have no place on screen: sound only.
16. **Manual scene change during a cue** stops the cue's sequence (as today); media already started keep playing.
17. **GO on a cue whose media is already playing** restarts the media from the beginning.
18. **UI**: a cue's elements are listed under it in the dock. Add media by dropping a file on the cue or with an "Add media" button in the edit window. Double-click: properties. Selection: placement in the Previews.
19. **Preload**: every cue media is opened when the show loads, ready on its first frame (uses more memory).

Open point (not in 1.5.0): the audio-file cover filter of 1.4.6 stays as is in 1.5.0. To look at for 1.5.1: keep OBS's classic behaviour without the filter.

Interface redesign (validated Dec 17, also in 1.5.0), from the design canvas "Multidestination Studio – refonte de l'interface":

20. The whole plugin UI follows the canvas palette (dark surfaces, green Preview, red Program, blue selection), whatever the OBS theme; OBS's own windows (Properties, Filters) are unchanged.
21. Inter font bundled with the plugin (OFL).
22. Validated changes: library files as a thumbnail grid (green outline: Preview, red: on air); blending edge blends laid out around the output; destination list shows "blended" / "locked" tags; Companion keys with a small top line and the new colors.
23. Companion texts follow the plugin's language setting (English by default), through module variables so placed buttons follow a language change; preset names change on reconnection.
24. One build for everything.
25. **Colors follow the OBS theme** (validated Dec 17, replaces "whatever the OBS theme" in 20): new setting **Settings → Appearance…**, default "Follow the OBS theme", or "Plugin colors". Yami, Grey, Acri, Classic, Rachni and Light get the palettes of the canvas pages "Thème …"; System and custom themes use the plugin colors. A theme change in OBS recolors the open studio at once. Green Preview, red Program and GO keep their colors; Light uses darker tones for tags. Companion keys keep fixed colors.
26. **Stop** (validated Dec 17, replaces 13 for the Stop button): stops the running cue (or the last one started) and fades out its media; the scene on air stays; the fade to black is removed. **Pause / Play**: one toggle button, pauses the running cue's media and waits (Companion button too).
27. **Media controls dock**: lists every media playing (cue media included), the selected source on top.
28. **Stop / fade "At end of"**: start when a chosen media of the same cue ends.
29. **Icons**: line icons instead of emoji / blue-filled icons, everywhere in the plugin.
30. **Placing a playing media** (Dec 18): Preview edits go on air at the next GO, or at once with "Apply to Program" (instant, no glide).
31. **Start "At end of"** for every element (Dec 18): list = media of the cue + media of the cue's scenes; "Then → at media end" removed; old cues converted on load (next element gets "At end of [that media]").
32. **Media length** in the cue editor list and settings (Dec 18).
33. Fixes (Dec 18): media no longer starts when added to a cue or when a show opens; media properties open in front of the cue editor (editor no longer modal); fade out at the natural end of a media (image and sound).
34. **Graphics dock** (Dec 19, validated by voice): graphics in the overlay (channel 29, under cue media), per graphic scenes + destinations (default all), folders whose targets the graphics inherit (no dialog when adding), green = Preview (goes on air with the next transition, fading with it), red = Program now + Preview, off = both; animated graphics restart when shown, loop per graphic; full screen by default; Sources dock "+ → Graphic" = current scene + all destinations; double-click = properties, right-click = menu with scenes and destinations.
35. **Settings → Cues and graphics…** (Dec 19): one switch per dock with a description, both off by default; a disabled dock is hidden, its content stays saved; disabling Graphics takes every graphic off air and out of Preview.
36. **Studio clock** (Dec 19, validated on a visual over a production screenshot): above "Modify the PGM", pill frame as wide as the button at 100 %; **Settings → Clock…** (show, 24 h / 12 h / computer, time zone, seconds, size 50–200 %, proportions kept, nothing moves).
37. **Autosave** (Dec 19): every 5 min if changed, in `<show>/Autosave`; light `.mdsshow` (media from the show's Media folder) + complete `.mdsshow` in the background when the media list changes; 10 + 2 copies; never touches the saved show. **Show → Backups** lists them and imports one as a new show; **Show → Import…** groups the three show imports.
38. **Graphics like sources** (Dec 19): clicked in the Preview (handles, guides, same right-click menu with transform and audio output); click next to it returns to the scene; never in the Sources dock (replaces the "+ → Graphic" entry of 34); folders have green / red.
39. **Overlay transition** (Dec 19, replaces the "next transition" rule of 34 and 30): a button under Transition (and in Companion) puts on air exactly what is green (adds and removes) and the cue media placement changes, with the current transition; scenes untouched. **Transition** only changes scenes.
40. **Graphic videos** (Dec 19): first frame paused in Preview only, restart when they go on air, listed in Media controls; without loop they leave Program at their end (cut by default, or a fade that ends with the media; right-click → End of media), and return to their first frame only once fully off air.
41. **Media controls** (Dec 19): every media source (video / audio only) playing or paused, without selecting it, with a large time-left countdown (amber < 10 s, red < 5 s, grey when paused). **Countdowns in the studio** under the T-bar: media on air only (scenes, cues, graphics), 3 at most then "+N", fades, **Settings → Countdowns…** (show, size).
42. **Default dock layout** (Dec 19): Scenes, Sources, Graphics, Cues, Media controls above Audio mixer, Transitions, Controls.
43. **Companion** (Dec 19, validated on a visual): no title lines; scene buttons green / red text at rest; STOP / STOP ALL; status = cue + media time; groups = source + position; Graphics to Preview / Program sections; Overlay transition in the Transition section. Module stays 4.0.0-multidestination.5.
44. **Overlay quick transitions** (Dec 19, validated on a visual): first entry of the quick transitions + menu, **Overlay transition ▸** with Cut and Fade only (graphics can only cut or fade); the button reads "<name> (overlay) (<ms>)", the middle column widens to fit it; not in Companion; stays enabled when a scene folder is selected.
45. **Column titles** (Dec 19, validated on a visual): Preview and Program centered above their column, halfway between the menu bar and the tile headers; same size and style.
46. **Simulator layout size** (1.5.1, Dec 19, validated on a visual; replaces the "view fitted to the layers" tried the same evening): **Layout size…** (width × height, default 1920 × 1080) and blue handles outside the room (right, bottom, corner; free proportions, steps of 10, view frozen while dragging); layers that would stick out are moved just enough to stay inside (sizes kept); saved with the show and in .mdslayout; live view keeps the proportions, centered, on a flat grey background (no grid).
47. **Quick transition hover and press feedback** (1.5.1, Dec 19, option A chosen on a visual, for consistency with Transition): hover highlight like Overgang overlay; lighter with a lighter outline and 1 px lower while pressed, then an intermediate shade for 150 ms after release; no progress fill.
48. **Test patterns** (1.5.1, Dec 20, validated on a visual): the Test pattern checkbox of Output blending becomes a list: None, Grid, Outline, Colour per output, White, Grey 50 %, Black, Ramp and steps, Colour bars; saved per destination ("test_pattern_kind", the old checkbox opens as Grid).
49. **Blending import / export** (1.5.1, Dec 20, validated on a visual): Import blending… / Export blending… at the bottom of the Output blending window, before Open outputs; .mdsblend file (BlendConfig + format "mds-blend" + screen resolution per output); import replaces after confirmation, undoable, not saved until Save changes; a screen is kept only if the same name and resolution exist here.
