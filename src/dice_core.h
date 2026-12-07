/* Dice state and the logic without drawing: adding/removing dice, rolling,
 * scattering them over the board without overlaps, the sum and a summary text.
 * Plain C without libc, so it builds into the app and into the host tests. */
#ifndef DICE_CORE_H
#define DICE_CORE_H

#include <stdint.h>

#define DICE_MAX 40
#define DICE_TYPES 6
extern const uint8_t DICE_SIDES[DICE_TYPES]; /* 4, 6, 8, 10, 12, 20 */

typedef struct {
  uint8_t sides;
  uint8_t value; /* 0 = not rolled yet */
  uint8_t rot;   /* turn of the shape, 256 = full circle */
  uint8_t pad;
  int16_t x, y;  /* centre on the board, screen coordinates */
} die_t;

typedef struct {
  uint8_t n;
  uint8_t size; /* edge of a die's box in pixels, the same for all */
  uint8_t pad[2];
  die_t d[DICE_MAX];
} dice_t;

typedef struct {
  int32_t x, y, w, h;
} dice_board_t;

typedef uint32_t (*dice_rng_t)(void);

void dice_clear(dice_t* s);
/* Adds an unrolled die; places it without moving the others when it fits,
 * else scatters all of them again smaller. 0 when full. */
int dice_add(dice_t* s, uint8_t sides, const dice_board_t* b, dice_rng_t rng);
void dice_remove(dice_t* s, int i);
/* Removes the most recently added die with that many sides; 0 if there is none. */
int dice_remove_last(dice_t* s, uint8_t sides);
/* New values and turns for all dice, scattered anew. */
void dice_roll(dice_t* s, const dice_board_t* b, dice_rng_t rng);
/* Sum of the values; *complete = 0 while a die is not rolled yet. */
int32_t dice_sum(const dice_t* s, int* complete);
/* Die box edge for n dice on the board. */
int dice_size_for(int n, const dice_board_t* b);
/* "2W6 + 1W20" (prefix "W" or "d"), dice in DICE_SIDES order. */
void dice_summary(const dice_t* s, const char* prefix, char* out, int cap);
/* Index of the die whose box contains (x, y), or -1. */
int dice_hit(const dice_t* s, int32_t x, int32_t y);

int32_t dice_isqrt(int32_t v);

#endif
