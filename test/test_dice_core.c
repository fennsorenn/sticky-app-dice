/* Host tests for the dice core: make test */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dice_core.h"

static int failures;
#define CHECK(c)                                                   \
  do {                                                             \
    if (!(c)) {                                                    \
      printf("%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #c); \
      failures++;                                                  \
    }                                                              \
  } while (0)

static uint32_t rng(void) { return (uint32_t)rand() << 16 ^ (uint32_t)rand(); }

static int overlaps(const dice_t* s) {
  for (int i = 0; i < s->n; i++)
    for (int j = i + 1; j < s->n; j++) {
      const int dx = s->d[i].x - s->d[j].x, dy = s->d[i].y - s->d[j].y;
      if (dx * dx + dy * dy < s->size * s->size) return 1;
    }
  return 0;
}

static int inside(const dice_t* s, const dice_board_t* b) {
  for (int i = 0; i < s->n; i++) {
    const int h = s->size / 2;
    if (s->d[i].x - h < b->x || s->d[i].x + h > b->x + b->w || s->d[i].y - h < b->y || s->d[i].y + h > b->y + b->h)
      return 0;
  }
  return 1;
}

int main(void) {
  srand(7);
  CHECK(dice_isqrt(0) == 0 && dice_isqrt(1) == 1 && dice_isqrt(99) == 9 && dice_isqrt(100) == 10);
  CHECK(dice_isqrt(2147395600) == 46340);

  const dice_board_t b = {0, 150, 480, 526};
  dice_t s;
  dice_clear(&s);
  char sum[64];
  dice_summary(&s, "W", sum, sizeof sum);
  CHECK(sum[0] == 0);

  CHECK(dice_add(&s, 6, &b, rng) && dice_add(&s, 20, &b, rng) && dice_add(&s, 6, &b, rng));
  dice_summary(&s, "W", sum, sizeof sum);
  CHECK(strcmp(sum, "2W6 + 1W20") == 0);
  int complete = 1;
  CHECK(dice_sum(&s, &complete) == 0 && !complete);

  dice_roll(&s, &b, rng);
  const int32_t total = dice_sum(&s, &complete);
  CHECK(complete && total >= 3 && total <= 32);
  for (int i = 0; i < s.n; i++) CHECK(s.d[i].value >= 1 && s.d[i].value <= s.d[i].sides);
  CHECK(!overlaps(&s) && inside(&s, &b));

  /* every face shows up, none outside the range */
  int seen[21] = {0};
  for (int r = 0; r < 4000; r++) {
    dice_roll(&s, &b, rng);
    seen[s.d[1].value]++;
  }
  for (int v = 1; v <= 20; v++) CHECK(seen[v] > 100);
  CHECK(seen[0] == 0);

  /* tap on a die finds it; removing keeps the others in place */
  const int16_t x2 = s.d[2].x, y2 = s.d[2].y;
  CHECK(dice_hit(&s, s.d[0].x, s.d[0].y) == 0);
  dice_remove(&s, 0);
  CHECK(s.n == 2 && s.d[1].x == x2 && s.d[1].y == y2);

  /* removing by type takes the newest die of that type */
  dice_clear(&s);
  dice_add(&s, 6, &b, rng);
  dice_add(&s, 20, &b, rng);
  dice_add(&s, 6, &b, rng);
  const int16_t x0 = s.d[0].x;
  CHECK(dice_remove_last(&s, 6));
  CHECK(s.n == 2 && s.d[0].sides == 6 && s.d[0].x == x0 && s.d[1].sides == 20);
  CHECK(!dice_remove_last(&s, 8));
  CHECK(s.n == 2);

  /* rolls turn the dice */
  int turned = 0;
  for (int r = 0; r < 20; r++) {
    const uint8_t before = s.d[1].rot;
    dice_roll(&s, &b, rng);
    turned += s.d[1].rot != before;
  }
  CHECK(turned > 10);

  /* fills up to DICE_MAX, stays on the board, mostly without overlaps */
  dice_clear(&s);
  for (int i = 0; i < DICE_MAX; i++) CHECK(dice_add(&s, DICE_SIDES[i % DICE_TYPES], &b, rng));
  CHECK(!dice_add(&s, 6, &b, rng));
  dice_roll(&s, &b, rng);
  CHECK(inside(&s, &b));
  CHECK(!overlaps(&s));
  printf("40 dice: size %d px\n", s.size);

  if (failures) return printf("%d failed\n", failures), 1;
  printf("dice_core: all tests passed\n");
  return 0;
}
