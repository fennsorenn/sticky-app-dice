# Architecture (app-dice)

Native app "Würfel"/"Dice" for the seed OS (`../os`), built against `../sdk` (sticky_api
v1 up to `accel`, incl. `random`, `set_motion`, `STICKY_EV_SHAKE`) into a loadable ELF,
installed to apps slot 0. Branch `feature/dice-app`.

| Module | Files | Status |
| --- | --- | --- |
| Core: dice set, sizing, random placement | `src/dice_core.{h,c}`, `test/test_dice_core.c` (`make test`) | implemented, host-tested |
| App UI: dice buttons, summary, board, sum, roll | `src/main.c`, `src/strings.h` | implemented; builds and loads on the device, shake untested on hardware. See [modules/app.md](modules/app.md) |
| Home icon (Lucide `dices`) | `src/icon.h` (generated) | implemented |

Key decisions:
- `dice_t` holds up to 40 dice `{sides, value (0 = unrolled), x, y}` and one shared box
  size.
- Size for n dice: `isqrt(board area / (2n))`, clamped to 34..130 px.
- Placement: random spots by rejection sampling, minimum centre distance
  `size + size/8`. If they don't fit, the dice shrink 10% and retry (up to 8 times,
  minimum 34 px); overlaps only as a last resort.
- Adding places the new die without moving the others when it fits, otherwise
  re-scatters all. Rolling sets new values and re-scatters. Removing keeps the other
  positions.
- State is saved in kv `"dice"`.
- The entry checks `api->size` up to `accel` and requires it.
- PC mock (`../devtools/mock_live.c`, not a repo) has `random`/`set_motion`/`accel` stubs,
  `x` = shake event and `MOCK_SEED`.
