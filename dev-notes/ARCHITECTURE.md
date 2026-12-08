# Architecture (app-dice)

Native app "Würfel"/"Dice" for the seed OS (`../os`), built against `../sdk` (sticky_api
v1 up to `accel`, incl. `random`, `set_motion`, `STICKY_EV_SHAKE`) into a loadable ELF,
installed to apps slot 0. Branch `feature/dice-app`.

| Module | Files | Status |
| --- | --- | --- |
| Core: dice set, sizing, random placement, rotation, remove-last | `src/dice_core.{h,c}`, `test/test_dice_core.c` (`make test`) | implemented, host-tested |
| App UI: dice buttons, summary, board (face-on die shapes), sum, roll, circle gesture | `src/main.c`, `src/strings.h` | implemented; built, tests pass, installed in slot 0. Not yet confirmed on hardware: shake, shape look, circle gesture. See [modules/app.md](modules/app.md) |
| Home icon (Lucide `dices`) | `src/icon.h` (generated) | implemented |

Key decisions:
- `dice_t` holds up to 40 dice `{sides, value (0 = unrolled), x, y, rot, pad}` and one
  shared box size. `rot` is a random turn (256 = full turn), set on add and roll.
- Size for n dice: `isqrt(board area / (2n))`, clamped to 34..130 px.
- Placement: random spots by rejection sampling, minimum centre distance
  `size + size/8`. If they don't fit, the dice shrink 10% and retry (up to 8 times,
  minimum 34 px); overlaps only as a last resort.
- Adding places the new die without moving the others when it fits, otherwise
  re-scatters all. Rolling sets new values and re-scatters. Removing keeps the other
  positions.
- State is saved in kv `"dice"`. Adding `rot` changed `die_t`'s size, so dice saved by
  the earlier build are discarded once.
- Circle gesture (`STICKY_EV_ROTATE` starting on a type button): clockwise adds a die of
  that type, counter-clockwise removes the newest one (`dice_remove_last`).
- The entry checks `api->size` up to `accel` and requires it.
- PC mock (`../devtools/mock_live.c`, not a repo) has `random`/`set_motion`/`accel` stubs,
  `x` = shake event, `rwX,Y` (clockwise) / `rcX,Y` (counter-clockwise) circle events, emulation of the device's thick
  lines, and `MOCK_SEED`.
