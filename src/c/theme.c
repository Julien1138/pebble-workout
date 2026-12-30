#include "theme.h"

Theme T;

void theme_apply(bool day) {
#ifdef PBL_BW
  GColor bg = day ? GColorWhite : GColorBlack, fg = day ? GColorBlack : GColorWhite;
  T = (Theme){.bg = bg, .fg = fg, .dim = fg, .faint = fg, .accent = fg, .ok = fg, .bad = fg, .cool = fg,
              .band = bg, .bar = fg, .bar_icon = bg, .select = fg};
  return;
#endif
  if (day) {
    T = (Theme){.bg = GColorWhite, .fg = GColorBlack, .dim = GColorDarkGray, .faint = GColorLightGray,
                .accent = GColorCobaltBlue, .ok = GColorIslamicGreen, .bad = GColorRed, .cool = GColorBlueMoon,
                .band = GColorCeleste, .bar = GColorBlack, .bar_icon = GColorWhite, .select = GColorCobaltBlue};
  } else {
    T = (Theme){.bg = GColorBlack, .fg = GColorWhite, .dim = GColorLightGray, .faint = GColorDarkGray,
                .accent = GColorChromeYellow, .ok = GColorGreen, .bad = GColorRed, .cool = GColorPictonBlue,
                .band = GColorOxfordBlue, .bar = GColorDarkGray, .bar_icon = GColorWhite, .select = GColorCobaltBlue};
  }
}

static void ln(GContext *ctx, GPoint c, int x1, int y1, int x2, int y2) {
  graphics_draw_line(ctx, GPoint(c.x + x1, c.y + y1), GPoint(c.x + x2, c.y + y2));
}
static void triangle(GContext *ctx, GPoint c, int x, int half) {  // pointe à droite
  for (int i = -half; i <= half; i++) {
    int w = (half - (i < 0 ? -i : i)) * 3 / 2 + 1;
    graphics_fill_rect(ctx, GRect(c.x + x, c.y + i, w, 1), 0, GCornerNone);
  }
}

void theme_draw_icon(GContext *ctx, GPoint c, Icon icon, GColor color) {  // 11 pixels de large
  graphics_context_set_stroke_color(ctx, color);
  graphics_context_set_fill_color(ctx, color);
  graphics_context_set_antialiased(ctx, true);
  graphics_context_set_stroke_width(ctx, 2);
  switch (icon) {
    case IC_CHECK: ln(ctx, c, -5, 0, -2, 4); ln(ctx, c, -2, 4, 5, -4); break;
    case IC_PLAY: triangle(ctx, c, -4, 6); break;
    case IC_PLUS: graphics_fill_rect(ctx, GRect(c.x - 5, c.y - 1, 11, 2), 0, GCornerNone);
      graphics_fill_rect(ctx, GRect(c.x - 1, c.y - 6, 2, 12), 0, GCornerNone); break;
    case IC_MINUS: graphics_fill_rect(ctx, GRect(c.x - 5, c.y - 1, 11, 2), 0, GCornerNone); break;
    case IC_UNDO:
      graphics_draw_arc(ctx, GRect(c.x - 5, c.y - 3, 11, 9), GOvalScaleModeFitCircle, DEG_TO_TRIGANGLE(-40), DEG_TO_TRIGANGLE(160));
      ln(ctx, c, -5, -3, 1, -3); ln(ctx, c, -5, -3, -2, -6); ln(ctx, c, -5, -3, -2, 0);
      break;
    case IC_SKIP: triangle(ctx, c, -6, 5); graphics_fill_rect(ctx, GRect(c.x + 3, c.y - 5, 2, 11), 0, GCornerNone); break;
    case IC_STOP: graphics_fill_rect(ctx, GRect(c.x - 5, c.y - 5, 10, 10), 1, GCornersAll); break;
    case IC_UP: ln(ctx, c, -5, 3, 0, -3); ln(ctx, c, 0, -3, 5, 3); break;
    case IC_DOWN: ln(ctx, c, -5, -3, 0, 3); ln(ctx, c, 0, 3, 5, -3); break;
    case IC_PAUSE:
      graphics_fill_rect(ctx, GRect(c.x - 4, c.y - 5, 3, 10), 0, GCornerNone);
      graphics_fill_rect(ctx, GRect(c.x + 1, c.y - 5, 3, 10), 0, GCornerNone);
      break;
    case IC_CLOSE: ln(ctx, c, -4, -4, 4, 4); ln(ctx, c, -4, 4, 4, -4); break;
    default: break;
  }
}

#ifdef PBL_ROUND
static int isqrt(int n) { int r = 0; while ((r + 1) * (r + 1) <= n) r++; return r; }
#endif

void theme_draw_bar(GContext *ctx, GRect b, Icon up, Icon select, Icon down) {
  const Icon icons[3] = {up, select, down};
  graphics_context_set_fill_color(ctx, T.bar);
#ifdef PBL_ROUND
  int r = b.size.w / 2;
  for (int y = 0; y < b.size.h; y++) {
    int dy = y - r, edge = r + isqrt(r * r - dy * dy);
    graphics_fill_rect(ctx, GRect(edge - BAR_W, y, BAR_W + 1, 1), 0, GCornerNone);
  }
  for (int i = 0; i < 3; i++) {
    int dy = (i - 1) * r * 11 / 20;
    theme_draw_icon(ctx, GPoint(r + isqrt(r * r - dy * dy) - BAR_W / 2 - (i == 1 ? 0 : 1), r + dy), icons[i], T.bar_icon);
  }
#else
  int x = b.size.w - BAR_W;
  graphics_fill_rect(ctx, GRect(x, 0, BAR_W, b.size.h), 0, GCornerNone);
  for (int i = 0; i < 3; i++) theme_draw_icon(ctx, GPoint(x + BAR_W / 2, b.size.h * (2 * i + 1) / 6), icons[i], T.bar_icon);
#endif
}
