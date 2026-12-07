# App UI (`src/main.c`)

Immediate-mode UI with `sticky_ui`. Status: implemented; built, unit tests pass, installed
in slot 0. Not yet confirmed on hardware: shake, the look of the die shapes, the circle
gesture.

## Screen (top to bottom)

- Buttons W4, W6, W8, W10, W12, W20 (EN: d4..d20): add a die.
- Summary like "2W6 + 1W20" and a Clear button.
- Board with the dice drawn as the solid seen face-on (see Drawing).
  - The number stays upright and uses the largest font that fits the front face's
    inscribed circle; "?" until rolled.
  - Empty board shows a hint (`S_EMPTY_N` = 5 lines in `src/strings.h`) that also
    explains the circle gesture.
- Bottom: the sum as a seven-segment number and a Roll button.

## Drawing

Each type is one entry in the table `SHAPES[]` of `shape_t`:

- `n`: outline point count; `np`: total points (outline first, then inner points).
- Line pairs: inner edges between points.
- `inset`: outline radius lost per pixel of ring width, x1000 (so the inset outline has
  the same ring width on every side).
- Front-face centre and inscribed radius, used to place and size the number.

Current shapes: d4 triangle; d6 square; d8 hexagon with front triangle; d10 hexagonal
outline with front kite; d12 decagon with front pentagon and spokes; d20 hexagon with a
smaller front triangle and its edges to the outline.

Rendering:

- Outline as a filled ring: scanline `fill_poly` of the outline in black, then of the
  inset outline in white. Reason: the host's thick `draw_line` (GfxRenderer::drawLine
  with width) only stacks 1-px lines downwards, so steep lines stayed thin and corner
  squares showed as dots.
- Inner edges: `thick_line` (1-px lines offset across the minor axis, round ends via
  `disc`).
- Rotation: the points are turned by the die's `rot` using a quarter sine table (no
  libm). The number is not rotated, since host text rotation only supports quarter
  turns.

To add a shape: add a `SHAPES[]` entry with outline points, inner points, line pairs,
`inset`, and front-face centre/radius.

## Input

- Tap a dice button: add a die (see placement in [../ARCHITECTURE.md](../ARCHITECTURE.md)).
- Tap a die: remove it.
- Circle gesture (`STICKY_EV_ROTATE`) whose touch-down point is on a type button:
  clockwise adds a die of that type, counter-clockwise removes the newest die of that type
  (`dice_remove_last(s, sides)`).
- Roll button, Action button or `STICKY_EV_SHAKE`: roll all dice (new values, new `rot`,
  re-scatter).
- Shake needs `set_motion(1)`, which the OS drops when the app leaves the front, so it is
  requested again in `on_resume`.

## State

- kv `"dice"` holds the dice set. `die_t` grew by `rot` + a pad byte, so a set saved by
  the earlier build is discarded once.

## Testing

- `make test` runs `test/test_dice_core.c`, incl. `dice_remove_last` and rotation changing
  on roll.
- The PC mock (`../devtools/mock_live.c`) emulates the device's thick lines and sends
  circle events with `rwX,Y` (clockwise) / `rcX,Y` (counter-clockwise).
