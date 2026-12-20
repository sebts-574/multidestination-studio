# Multidestination Studio 1.5.1

New since **1.5.0**. Windows, macOS and Linux · OBS Studio 31.1 or later.

## Improved
- **MDS Simulator — layout size**: the room no longer has to be 16:9. Drag the blue handles outside the room (right side, bottom, corner; width and height are free) or click **Layout size…** to type width × height, for example 1920 × 600 for a low, wide room. Layers keep their size; a layer that would stick out is moved just enough to stay inside. The size is saved with the show and in `.mdslayout` files (older shows and layouts open at 1920 × 1080).
- **MDS Simulator — live view**: the layout keeps its proportions, centered on a plain neutral grey background (no more dark borders or grid lines).
- **Quick transitions**: they light up under the mouse like the other buttons, and react when pressed like **Transition**: lighter and one pixel lower while held, then a brief intermediate shade when released.
- **MDS Simulator — help**: the help text moved into an ⓘ tooltip at the end of the toolbar, so the window can be made lower.
- **Output blending — test patterns**: **Test pattern** is now a list with eight patterns, shown on the outputs through the blends, gamma and black level: **Grid** (as before), **Outline** (red edge all around the destination, diagonals, circle and 100 px ticks, to bring every edge onto the screen), **Colour per output** (one colour per projector, to see what each one covers), **White**, **Grey 50 %**, **Black** (to even out the overlaps and set the black level), **Ramp and steps** and **Colour bars** (brightness and colours of the projectors). Shows where the test pattern was on open with **Grid**.
- **Output blending — import and export**: **Export blending…** saves the whole blending of a destination to a `.mdsblend` file (layout size, outputs, blends, gamma, curve, black level, corner pin, test pattern and output screens); **Import blending…** loads one into the Output blending window, to prepare a room on another computer. A screen is kept only if it exists on this computer with the same resolution (otherwise choose it); Ctrl+Z undoes the import, and nothing is saved until **Save changes**.

## Fixed
- **Program tiles during a fade to black**: the studio Program tiles faded to grey, then jumped to black at the end (with a few dark specks). They now fade cleanly to black. The real outputs were not affected.

## Documentation
- The PDF guides are updated and now named 1.5.1.

## Installation
Same files and steps as 1.5.0, with 1.5.1 in their names: see the [README](https://github.com/sebts-574/multidestination-studio#installation). The Companion module is unchanged (4.0.0-multidestination.5).
