#include "dice_core.h"

const uint8_t DICE_SIDES[DICE_TYPES] = {4, 6, 8, 10, 12, 20};

enum {
  SIZE_MAX_PX = 130,
  SIZE_MIN_PX = 34,
  TRIES = 80,   /* random spots tried per die */
  SHRINKS = 8,  /* times the dice get 10 % smaller when they do not fit */
};

int32_t dice_isqrt(int32_t v) {
  if (v <= 0) return 0;
  int32_t r = 0, bit = 1 << 30;
  while (bit > v) bit >>= 2;
  while (bit) {
    if (v >= r + bit) {
      v -= r + bit;
      r = (r >> 1) + bit;
    } else {
      r >>= 1;
    }
    bit >>= 2;
  }
  return r;
}

void dice_clear(dice_t* s) {
  s->n = 0;
  s->size = 0;
}

int dice_size_for(int n, const dice_board_t* b) {
  if (n < 1) n = 1;
  /* half of the board's area per die leaves room to scatter */
  int32_t size = dice_isqrt(b->w * b->h / (n * 2));
  if (size > SIZE_MAX_PX) size = SIZE_MAX_PX;
  if (size < SIZE_MIN_PX) size = SIZE_MIN_PX;
  return (int)size;
}

static int32_t span(int32_t len, int size) { return len - size > 0 ? len - size : 1; }

/* A free random spot for die i among dice 0..i-1 (and others in `fixed`); 0 if none found. */
static int place(dice_t* s, int i, int count, const dice_board_t* b, dice_rng_t rng) {
  const int size = s->size;
  const int32_t gap = size + size / 8;
  for (int t = 0; t < TRIES; t++) {
    const int32_t x = b->x + size / 2 + (int32_t)(rng() % (uint32_t)span(b->w, size));
    const int32_t y = b->y + size / 2 + (int32_t)(rng() % (uint32_t)span(b->h, size));
    int free = 1;
    for (int j = 0; j < count && free; j++) {
      if (j == i) continue;
      const int32_t dx = x - s->d[j].x, dy = y - s->d[j].y;
      if (dx * dx + dy * dy < gap * gap) free = 0;
    }
    if (free) {
      s->d[i].x = (int16_t)x;
      s->d[i].y = (int16_t)y;
      return 1;
    }
  }
  return 0;
}

/* Scatters all dice; shrinks them until they fit (overlaps only as a last resort). */
static void scatter(dice_t* s, const dice_board_t* b, dice_rng_t rng) {
  int size = dice_size_for(s->n, b);
  for (int attempt = 0; attempt <= SHRINKS; attempt++) {
    s->size = (uint8_t)size;
    int ok = 1;
    for (int i = 0; i < s->n && ok; i++) ok = place(s, i, i, b, rng);
    if (ok) return;
    size = size * 9 / 10;
    if (size < SIZE_MIN_PX) size = SIZE_MIN_PX;
  }
  for (int i = 0; i < s->n; i++) {
    if (!place(s, i, i, b, rng)) {
      s->d[i].x = (int16_t)(b->x + size / 2 + (int32_t)(rng() % (uint32_t)span(b->w, size)));
      s->d[i].y = (int16_t)(b->y + size / 2 + (int32_t)(rng() % (uint32_t)span(b->h, size)));
    }
  }
}

int dice_add(dice_t* s, uint8_t sides, const dice_board_t* b, dice_rng_t rng) {
  if (s->n >= DICE_MAX) return 0;
  const int i = s->n++;
  s->d[i].sides = sides;
  s->d[i].value = 0;
  s->d[i].rot = (uint8_t)rng();
  const int want = dice_size_for(s->n, b);
  if (i == 0 || want < s->size || !place(s, i, s->n, b, rng)) scatter(s, b, rng);
  return 1;
}

void dice_remove(dice_t* s, int i) {
  if (i < 0 || i >= s->n) return;
  for (int j = i; j + 1 < s->n; j++) s->d[j] = s->d[j + 1];
  s->n--;
}

int dice_remove_last(dice_t* s, uint8_t sides) {
  for (int i = s->n - 1; i >= 0; i--) {
    if (s->d[i].sides != sides) continue;
    dice_remove(s, i);
    return 1;
  }
  return 0;
}

void dice_roll(dice_t* s, const dice_board_t* b, dice_rng_t rng) {
  for (int i = 0; i < s->n; i++) {
    s->d[i].value = (uint8_t)(1 + rng() % s->d[i].sides);
    s->d[i].rot = (uint8_t)rng();
  }
  scatter(s, b, rng);
}

int32_t dice_sum(const dice_t* s, int* complete) {
  int32_t sum = 0;
  int all = 1;
  for (int i = 0; i < s->n; i++) {
    if (!s->d[i].value) all = 0;
    sum += s->d[i].value;
  }
  if (complete) *complete = all;
  return sum;
}

static void cat(char* out, int cap, int* pos, const char* str) {
  while (*str && *pos < cap - 1) out[(*pos)++] = *str++;
  out[*pos] = 0;
}

static void cat_int(char* out, int cap, int* pos, int v) {
  char tmp[12];
  int n = 0;
  do {
    tmp[n++] = (char)('0' + v % 10);
    v /= 10;
  } while (v && n < 11);
  while (n && *pos < cap - 1) out[(*pos)++] = tmp[--n];
  out[*pos] = 0;
}

void dice_summary(const dice_t* s, const char* prefix, char* out, int cap) {
  int pos = 0;
  out[0] = 0;
  for (int t = 0; t < DICE_TYPES; t++) {
    int count = 0;
    for (int i = 0; i < s->n; i++) count += s->d[i].sides == DICE_SIDES[t];
    if (!count) continue;
    if (pos) cat(out, cap, &pos, " + ");
    cat_int(out, cap, &pos, count);
    cat(out, cap, &pos, prefix);
    cat_int(out, cap, &pos, DICE_SIDES[t]);
  }
}

int dice_hit(const dice_t* s, int32_t x, int32_t y) {
  const int32_t half = s->size / 2;
  for (int i = s->n - 1; i >= 0; i--) {
    const int32_t dx = x - s->d[i].x, dy = y - s->d[i].y;
    if (dx >= -half && dx <= half && dy >= -half && dy <= half) return i;
  }
  return -1;
}
