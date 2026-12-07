# App UI (`src/main.c`)

Immediate-mode UI with `sticky_ui`. Status: implemented; builds and loads on the device,
shake untested on hardware.

## Screen (top to bottom)

- Buttons W4, W6, W8, W10, W12, W20 (EN: d4..d20): add a die.
- Summary like "2W6 + 1W20" and a Clear button.
- Board with the dice as shapes:
  - W4 triangle, W6 square, W8 diamond, W10 kite with a chevron, W12 pentagon,
    W20 hexagon with an inner triangle.
  - The number uses the largest font that fits; "?" until rolled.
- Bottom: the sum as a seven-segment number and a Roll button.

## Input

- Tap a dice button: add a die (see placement in [../ARCHITECTURE.md](../ARCHITECTURE.md)).
- Tap a die: remove it.
- Roll button, Action button or `STICKY_EV_SHAKE`: roll all dice.
- Shake needs `set_motion(1)`, which the OS drops when the app leaves the front, so it is
  requested again in `on_resume`.

## State

- kv `"dice"` holds the dice set.
