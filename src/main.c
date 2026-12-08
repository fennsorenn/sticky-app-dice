/* Dice roller app for the seed OS.
 *
 * Top: one button per die type (W4..W20) adds a die; a circle drawn from
 * a button adds one of that type per turn clockwise and removes the newest
 * one counter-clockwise (STICKY_EV_ROTATE). Below: what is on the
 * board ("2W6 + 1W20") and Clear. The board shows the dice as the solids
 * seen face-on, turned at random, at random places with their numbers
 * upright; tapping one removes it. Bottom: the sum
 * and Roll. The Action button and shaking the device roll as well
 * (api->set_motion, STICKY_EV_SHAKE). Numbers come from the hardware random
 * generator (api->random).
 */
#include <stddef.h>
#include <sticky_api.h>
#include <sticky_ui.h>

#include "dice_core.h"
#include "icon.h"
#include "strings.h"

static const sticky_api_t* g_api;
static dice_t g_dice;

enum { TOP_H = 76, ROW_Y = 84, ROW_H = 56, BOARD_Y = 150, BOTTOM_H = 124 };

static uint32_t rng(void) { return g_api->random(); }

static dice_board_t board(void) {
  const dice_board_t b = {8, BOARD_Y, sui_width() - 16, sui_height() - BOARD_Y - BOTTOM_H - 4};
  return b;
}

static void save(void) { g_api->kv_set("dice", &g_dice, sizeof g_dice); }

static void roll(void) {
  if (!g_dice.n) return;
  sui_begin(g_api, NULL); /* board() needs the screen size */
  const dice_board_t b = board();
  dice_roll(&g_dice, &b, rng);
  save();
  g_api->request_redraw(STICKY_REDRAW_FAST);
}

/* ---- die shapes ---- */

/* Each die is drawn as the solid seen face-on: a filled outline ring, the
 * edges of the front face (and the ones around it) as thinner lines, and the
 * number upright on the front face. Points are unit vectors x1000, y down;
 * the first `n` of them are the outline, `lines` join pairs of points. */
typedef struct {
  uint8_t n, np, nl;
  int16_t inset;           /* outline radius lost per pixel of ring width, x1000 */
  int16_t face_x, face_y;  /* centre of the front face */
  int16_t face_r;          /* radius of the circle that fits in the front face */
  const int16_t (*p)[2];
  const uint8_t (*lines)[2];
} shape_t;

static const int16_t P_D4[][2] = {{0, -1000}, {866, 500}, {-866, 500}};
static const int16_t P_D6[][2] = {{-707, -707}, {707, -707}, {707, 707}, {-707, 707}};
/* hexagon (pointy top); the d20 adds its smaller front triangle */
static const int16_t P_D8[][2] = {{0, -1000}, {866, -500}, {866, 500}, {0, 1000}, {-866, 500}, {-866, -500}};
static const uint8_t L_D8[][2] = {{0, 2}, {2, 4}, {4, 0}};
static const int16_t P_D10[][2] = {{0, -1000}, {950, -100}, {950, 250}, {0, 950}, {-950, 250},
                                   {-950, -100}, {680, 240}, {0, 640}, {-680, 240}};
static const uint8_t L_D10[][2] = {{0, 6}, {6, 7}, {7, 8}, {8, 0}, {6, 2}, {8, 4}, {7, 3}};
/* decagon, the front pentagon and a spoke from each of its corners */
static const int16_t P_D12[][2] = {{0, -1000}, {588, -809}, {951, -309}, {951, 309}, {588, 809},
                                   {0, 1000},  {-588, 809}, {-951, 309}, {-951, -309}, {-588, -809},
                                   {0, -600},  {571, -185}, {353, 485},  {-353, 485}, {-571, -185}};
static const uint8_t L_D12[][2] = {{10, 11}, {11, 12}, {12, 13}, {13, 14}, {14, 10},
                                   {10, 0},  {11, 2},  {12, 4},  {13, 6},  {14, 8}};
static const int16_t P_D20[][2] = {{0, -1000}, {866, -500}, {866, 500}, {0, 1000}, {-866, 500},
                                   {-866, -500}, {0, -650}, {563, 325}, {-563, 325}};
static const uint8_t L_D20[][2] = {{6, 7}, {7, 8}, {8, 6}, {6, 0}, {6, 1}, {6, 5},
                                   {7, 1}, {7, 2}, {7, 3}, {8, 3}, {8, 4}, {8, 5}};

static const shape_t SHAPES[DICE_TYPES] = {
    {3, 3, 0, 2000, 0, 0, 500, P_D4, NULL},
    {4, 4, 0, 1414, 0, 0, 707, P_D6, NULL},
    {6, 6, 3, 1155, 0, 0, 500, P_D8, L_D8},
    {6, 9, 7, 1150, 0, 120, 440, P_D10, L_D10},
    {10, 15, 10, 1051, 0, 0, 485, P_D12, L_D12},
    {6, 9, 12, 1155, 0, 0, 325, P_D20, L_D20},
};
#define SHAPE_POINTS 15

/* sin of rot/256 of a turn for the first quarter, x1000 */
static const int16_t SIN_Q[65] = {0,   25,  49,  74,  98,  122, 147, 171, 195, 219, 243, 267, 290,
                                  314, 337, 360, 383, 405, 428, 450, 471, 493, 514, 535, 556, 576,
                                  596, 615, 634, 653, 672, 690, 707, 724, 741, 757, 773, 788, 803,
                                  818, 831, 845, 858, 870, 882, 893, 904, 914, 924, 933, 942, 950,
                                  957, 964, 970, 976, 981, 985, 989, 992, 995, 997, 999, 1000, 1000};

static int32_t sin_t(int a) {
  a &= 255;
  if (a < 64) return SIN_Q[a];
  if (a < 128) return SIN_Q[128 - a];
  if (a < 192) return -SIN_Q[a - 128];
  return -SIN_Q[256 - a];
}

typedef struct {
  int32_t cx, cy, r, c, s; /* centre, radius, cos/sin x1000 */
} xform_t;

static void place_pt(const xform_t* t, int32_t ux, int32_t uy, int32_t r, int32_t* x, int32_t* y) {
  const int32_t rx = (ux * t->c - uy * t->s) / 1000, ry = (ux * t->s + uy * t->c) / 1000;
  *x = t->cx + rx * r / 1000;
  *y = t->cy + ry * r / 1000;
}

/* Fills a convex or concave polygon by scanlines (pixel centres inside). */
static void fill_poly(const int32_t* px, const int32_t* py, int n, int32_t black) {
  int32_t ymin = py[0], ymax = py[0];
  for (int i = 1; i < n; i++) {
    if (py[i] < ymin) ymin = py[i];
    if (py[i] > ymax) ymax = py[i];
  }
  for (int32_t y = ymin; y <= ymax; y++) {
    const int32_t yc = 2 * y + 1;
    int32_t xs[SHAPE_POINTS];
    int k = 0;
    for (int i = 0; i < n; i++) {
      const int j = (i + 1) % n;
      if ((2 * py[i] <= yc) == (2 * py[j] <= yc)) continue;
      const int32_t x = px[i] + (yc - 2 * py[i]) * (px[j] - px[i]) / (2 * (py[j] - py[i]));
      int m = k++;
      while (m > 0 && xs[m - 1] > x) {
        xs[m] = xs[m - 1];
        m--;
      }
      xs[m] = x;
    }
    for (int m = 0; m + 1 < k; m += 2)
      if (xs[m + 1] > xs[m]) g_api->fill_rect(xs[m], y, xs[m + 1] - xs[m], 1, black);
  }
}

static void disc(int32_t cx, int32_t cy, int32_t rad) {
  for (int32_t dy = -rad; dy <= rad; dy++) {
    const int32_t half = dice_isqrt(rad * rad - dy * dy);
    g_api->fill_rect(cx - half, cy + dy, 2 * half + 1, 1, 1);
  }
}

/* A line w pixels wide with round ends. (The host's draw_line widens lines
 * only downwards, which leaves steep lines thin.) */
static void thick_line(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t w) {
  const int32_t dx = x2 > x1 ? x2 - x1 : x1 - x2, dy = y2 > y1 ? y2 - y1 : y1 - y2;
  for (int32_t i = 0; i < w; i++) {
    const int32_t o = i - (w - 1) / 2;
    if (dy > dx)
      g_api->draw_line(x1 + o, y1, x2 + o, y2, 1, 1);
    else
      g_api->draw_line(x1, y1 + o, x2, y2 + o, 1, 1);
  }
  if (w >= 3) {
    disc(x1, y1, w / 2);
    disc(x2, y2, w / 2);
  }
}

static const shape_t* shape_for(int sides) {
  for (int t = 0; t < DICE_TYPES; t++)
    if (DICE_SIDES[t] == sides) return &SHAPES[t];
  return &SHAPES[1];
}

/* Largest bold font whose text fits a circle of radius rad. */
static int32_t fitting_font(const char* s, int32_t rad) {
  static const int32_t fonts[] = {STICKY_FONT_LARGE, STICKY_FONT_MEDIUM, STICKY_FONT_NORMAL};
  const int32_t d = 2 * rad * 11 / 10; /* the glyphs' tops and bottoms leave room */
  for (int i = 0; i < 3; i++) {
    const int32_t w = g_api->text_width(fonts[i], s, STICKY_TEXT_BOLD), h = g_api->line_height(fonts[i]) * 3 / 4;
    if (w * w + h * h <= d * d) return fonts[i];
  }
  return STICKY_FONT_SMALL;
}

static void draw_die(const die_t* d, int size) {
  const shape_t* sh = shape_for(d->sides);
  const xform_t t = {d->x, d->y, size / 2, sin_t(d->rot + 64), sin_t(d->rot)};
  const int32_t lw = size / 16 > 2 ? size / 16 : 2;
  const int32_t lw2 = lw * 2 / 3 > 1 ? lw * 2 / 3 : 1;

  int32_t px[SHAPE_POINTS], py[SHAPE_POINTS];
  for (int i = 0; i < sh->n; i++) place_pt(&t, sh->p[i][0], sh->p[i][1], t.r, &px[i], &py[i]);
  fill_poly(px, py, sh->n, 1);
  const int32_t inner = t.r - lw * sh->inset / 1000;
  for (int i = 0; i < sh->n; i++) place_pt(&t, sh->p[i][0], sh->p[i][1], inner, &px[i], &py[i]);
  fill_poly(px, py, sh->n, 0);

  for (int i = 0; i < sh->np; i++) place_pt(&t, sh->p[i][0], sh->p[i][1], t.r - lw / 2, &px[i], &py[i]);
  for (int i = 0; i < sh->nl; i++) {
    const uint8_t a = sh->lines[i][0], b = sh->lines[i][1];
    thick_line(px[a], py[a], px[b], py[b], lw2);
  }

  char b[4];
  b[0] = 0;
  if (d->value)
    sui_cat_int(b, sizeof b, d->value);
  else
    sui_cat(b, sizeof b, "?");
  int32_t fx, fy;
  place_pt(&t, sh->face_x, sh->face_y, t.r, &fx, &fy);
  const int32_t font = fitting_font(b, (t.r - lw) * sh->face_r / 1000);
  sui_text_centered(font, fx, fy - g_api->line_height(font) / 2, b, STICKY_TEXT_BOLD);
}

/* ---- screen ---- */

static void screen(void) {
  const int32_t w = sui_width(), h = sui_height();
  char b[96];

  /* add buttons */
  const int32_t bw = w / DICE_TYPES;
  for (int t = 0; t < DICE_TYPES; t++) {
    b[0] = 0;
    sui_cat(b, sizeof b, S_PREFIX);
    sui_cat_int(b, sizeof b, DICE_SIDES[t]);
    if (sui_button(t * bw + 2, 2, bw - 4, TOP_H - 4, b, SUI_BOLD)) {
      const dice_board_t bd = board();
      if (dice_add(&g_dice, DICE_SIDES[t], &bd, rng)) {
        save();
        g_api->request_redraw(STICKY_REDRAW_FAST);
      }
      return;
    }
  }

  /* summary and Clear */
  const int32_t clear_w = 130;
  if (g_dice.n) {
    dice_summary(&g_dice, S_PREFIX, b, sizeof b);
    int32_t font = STICKY_FONT_MEDIUM;
    if (g_api->text_width(font, b, 0) > w - clear_w - 32) font = STICKY_FONT_NORMAL;
    if (g_api->text_width(font, b, 0) > w - clear_w - 32) font = STICKY_FONT_SMALL;
    sui_text(font, 16, ROW_Y + (ROW_H - g_api->line_height(font)) / 2, b, 0);
    if (sui_button(w - clear_w - 8, ROW_Y, clear_w, ROW_H, S_CLEAR, 0)) {
      dice_clear(&g_dice);
      save();
      g_api->request_redraw(STICKY_REDRAW_FAST);
      return;
    }
  }
  sui_fill(0, BOARD_Y - 4, w, 2, 1);

  /* board */
  const dice_board_t bd = board();
  if (!g_dice.n) {
    const int32_t lh = g_api->line_height(STICKY_FONT_NORMAL);
    int32_t y = bd.y + bd.h / 2 - S_EMPTY_N * lh / 2;
    for (int i = 0; i < S_EMPTY_N; i++, y += lh) sui_text_centered(STICKY_FONT_NORMAL, w / 2, y, S_EMPTY[i], 0);
  } else if (sui_drawing()) {
    for (int i = 0; i < g_dice.n; i++) draw_die(&g_dice.d[i], g_dice.size);
  } else {
    for (int i = g_dice.n - 1; i >= 0; i--) {
      const int32_t half = g_dice.size / 2;
      if (sui_tap_in(g_dice.d[i].x - half, g_dice.d[i].y - half, g_dice.size, g_dice.size)) {
        dice_remove(&g_dice, i);
        save();
        g_api->request_redraw(STICKY_REDRAW_FAST);
        return;
      }
    }
  }

  /* sum and Roll */
  const int32_t top = h - BOTTOM_H;
  sui_fill(0, top, w, 2, 1);
  sui_text(STICKY_FONT_NORMAL, 24, top + 12, S_SUM, 0);
  if (g_dice.n) {
    int complete = 0;
    const int32_t sum = dice_sum(&g_dice, &complete);
    if (complete)
      sui_number(24, top + 44, 64, sum, 1);
    else
      sui_text(STICKY_FONT_LARGE, 24, top + 56, "?", STICKY_TEXT_BOLD);
  }
  if (sui_button(w - 228, top + 18, 212, BOTTOM_H - 36, S_ROLL, g_dice.n ? SUI_BOLD | SUI_SELECTED : 0)) roll();
}

/* ---- app callbacks ---- */

static int dice_start(void) {
  if (g_api->kv_get("dice", &g_dice, sizeof g_dice) != (int32_t)sizeof g_dice || g_dice.n > DICE_MAX) dice_clear(&g_dice);
  return 0;
}

static void dice_resume(void) {
  g_api->set_motion(1); /* shake to roll; the OS turns it off when the app leaves */
  g_api->request_redraw(STICKY_REDRAW_FAST);
}

static void dice_pause(void) { g_api->set_motion(0); }

static void dice_event(const sticky_event_t* ev) {
  if (ev->type == STICKY_EV_SHAKE || (ev->type == STICKY_EV_BUTTON && ev->code == STICKY_BTN_ACTION)) {
    roll();
    return;
  }
  if (ev->type == STICKY_EV_ROTATE) {
    sui_begin(g_api, NULL); /* screen and board size */
    if (ev->y >= TOP_H) return;
    int t = ev->x / (sui_width() / DICE_TYPES);
    if (t >= DICE_TYPES) t = DICE_TYPES - 1;
    const dice_board_t bd = board();
    const int changed = ev->code == STICKY_ROTATE_CW ? dice_add(&g_dice, DICE_SIDES[t], &bd, rng)
                                                     : dice_remove_last(&g_dice, DICE_SIDES[t]);
    if (changed) {
      save();
      g_api->request_redraw(STICKY_REDRAW_FAST);
    }
    return;
  }
  if (ev->type != STICKY_EV_TAP) return;
  sui_begin(g_api, ev);
  screen();
}

static void dice_draw(void) {
  sui_begin(g_api, NULL);
  g_api->clear();
  screen();
}

static const sticky_app_t g_app = {
    .api_version = STICKY_API_VERSION,
    .name = S_APP_NAME,
    .on_start = dice_start,
    .on_resume = dice_resume,
    .on_pause = dice_pause,
    .on_event = dice_event,
    .on_draw = dice_draw,
    .icon = kIcon,
};

STICKY_APP_ENTRY {
  g_api = api;
  /* needs random, set_motion and accel (the newest v1 functions) */
  if (api->version < 1 || api->size < offsetof(sticky_api_t, accel) + sizeof(api->accel)) return 0;
  return &g_app;
}
