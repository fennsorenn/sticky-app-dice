/* Dice roller app for the seed OS.
 *
 * Top: one button per die type (W4..W20) adds a die. Below: what is on the
 * board ("2W6 + 1W20") and Clear. The board shows the dice as shapes (W4
 * triangle, W6 square, W8 diamond, W10 kite, W12 pentagon, W20 hexagon) at
 * random places with their numbers; tapping one removes it. Bottom: the sum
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

/* Corner points as unit vectors x1000, y down. */
typedef struct {
  int n;
  int16_t p[6][2];
} poly_t;
static const poly_t SHAPE_D4 = {3, {{0, -750}, {866, 750}, {-866, 750}}};
static const poly_t SHAPE_D8 = {4, {{0, -1000}, {800, 0}, {0, 1000}, {-800, 0}}};
static const poly_t SHAPE_D10 = {4, {{0, -1000}, {920, 150}, {0, 900}, {-920, 150}}};
static const poly_t SHAPE_D12 = {5, {{0, -1000}, {951, -309}, {588, 809}, {-588, 809}, {-951, -309}}};
static const poly_t SHAPE_D20 = {6, {{0, -1000}, {866, -500}, {866, 500}, {0, 1000}, {-866, 500}, {-866, -500}}};

static void line(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t lw) {
  g_api->draw_line(x1, y1, x2, y2, lw, 1);
}

static void polygon(int32_t cx, int32_t cy, int32_t r, const poly_t* s, int32_t lw) {
  for (int i = 0; i < s->n; i++) {
    const int j = (i + 1) % s->n;
    const int32_t x1 = cx + s->p[i][0] * r / 1000, y1 = cy + s->p[i][1] * r / 1000;
    const int32_t x2 = cx + s->p[j][0] * r / 1000, y2 = cy + s->p[j][1] * r / 1000;
    line(x1, y1, x2, y2, lw);
    sui_fill(x1 - lw / 2, y1 - lw / 2, lw, lw, 1); /* closes the corner */
  }
}

/* Largest bold font whose text fits a box of width w and height h. */
static int32_t fitting_font(const char* s, int32_t w, int32_t h) {
  static const int32_t fonts[] = {STICKY_FONT_LARGE, STICKY_FONT_MEDIUM, STICKY_FONT_NORMAL};
  for (int i = 0; i < 3; i++)
    if (g_api->text_width(fonts[i], s, STICKY_TEXT_BOLD) <= w && g_api->line_height(fonts[i]) <= h) return fonts[i];
  return STICKY_FONT_SMALL;
}

static void draw_die(const die_t* d, int size) {
  const int32_t r = size / 2, cx = d->x, cy = d->y;
  const int32_t lw = size / 20 > 3 ? size / 20 : 3;
  int32_t ty = cy;      /* centre of the number */
  int32_t room = r;     /* width and height free for the number */
  switch (d->sides) {
    case 4:
      polygon(cx, cy, r, &SHAPE_D4, lw);
      ty = cy + r / 4;
      room = r * 3 / 4;
      break;
    case 6: {
      const int32_t half = r * 85 / 100;
      g_api->draw_rect(cx - half, cy - half, 2 * half, 2 * half, lw, 1);
      room = half * 3 / 2;
      break;
    }
    case 8:
      polygon(cx, cy, r, &SHAPE_D8, lw);
      room = r * 3 / 4;
      break;
    case 10: {
      polygon(cx, cy, r, &SHAPE_D10, lw);
      /* the face's lower edges under the number */
      const int32_t lw2 = lw / 2 > 2 ? lw / 2 : 2;
      line(cx - r * 920 / 1000, cy + r * 150 / 1000, cx, cy + r * 450 / 1000, lw2);
      line(cx, cy + r * 450 / 1000, cx + r * 920 / 1000, cy + r * 150 / 1000, lw2);
      ty = cy - r / 8;
      room = r * 3 / 4;
      break;
    }
    case 12:
      polygon(cx, cy, r, &SHAPE_D12, lw);
      room = r * 6 / 5;
      break;
    default: { /* 20: hexagon with the front triangle */
      polygon(cx, cy, r, &SHAPE_D20, lw);
      const int32_t lw2 = lw / 2 > 2 ? lw / 2 : 2;
      line(cx, cy - r, cx + r * 866 / 1000, cy + r / 2, lw2);
      line(cx + r * 866 / 1000, cy + r / 2, cx - r * 866 / 1000, cy + r / 2, lw2);
      line(cx - r * 866 / 1000, cy + r / 2, cx, cy - r, lw2);
      ty = cy + r / 8;
      room = r * 3 / 4;
      break;
    }
  }
  char b[4];
  b[0] = 0;
  if (d->value)
    sui_cat_int(b, sizeof b, d->value);
  else
    sui_cat(b, sizeof b, "?");
  const int32_t font = fitting_font(b, room, room);
  const int32_t lh = g_api->line_height(font);
  sui_text_centered(font, cx, ty - lh / 2, b, STICKY_TEXT_BOLD);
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
    int32_t y = bd.y + bd.h / 2 - 2 * lh;
    for (int i = 0; i < 4; i++, y += lh) sui_text_centered(STICKY_FONT_NORMAL, w / 2, y, S_EMPTY[i], 0);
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
