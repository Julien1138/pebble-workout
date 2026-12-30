#include "theme.h"

Theme T;

void theme_apply(bool day) {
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

void theme_draw_icon(GContext *ctx, GPoint c, Icon icon, GColor color) {
  graphics_context_set_stroke_color(ctx, color);
  graphics_context_set_fill_color(ctx, color);
  graphics_context_set_stroke_width(ctx, 3);
  switch (icon) {
    case IC_CHECK: ln(ctx, c, -7, 0, -2, 6); ln(ctx, c, -2, 6, 8, -6); break;
    case IC_PLAY: triangle(ctx, c, -5, 8); break;
    case IC_PLUS: ln(ctx, c, -7, 0, 7, 0); ln(ctx, c, 0, -7, 0, 7); break;
    case IC_MINUS: ln(ctx, c, -7, 0, 7, 0); break;
    case IC_UNDO:
      graphics_draw_arc(ctx, GRect(c.x - 7, c.y - 5, 15, 13), GOvalScaleModeFitCircle, DEG_TO_TRIGANGLE(-60), DEG_TO_TRIGANGLE(150));
      ln(ctx, c, -9, -5, 0, -5); ln(ctx, c, -9, -5, -5, -9); ln(ctx, c, -9, -5, -5, -1);
      break;
    case IC_SKIP: triangle(ctx, c, -7, 7); graphics_fill_rect(ctx, GRect(c.x + 5, c.y - 7, 3, 15), 0, GCornerNone); break;
    case IC_STOP: graphics_fill_rect(ctx, GRect(c.x - 6, c.y - 6, 13, 13), 2, GCornersAll); break;
    case IC_UP: ln(ctx, c, -7, 4, 0, -4); ln(ctx, c, 0, -4, 7, 4); break;
    case IC_DOWN: ln(ctx, c, -7, -4, 0, 4); ln(ctx, c, 0, 4, 7, -4); break;
    case IC_PAUSE:
      graphics_fill_rect(ctx, GRect(c.x - 5, c.y - 6, 4, 13), 0, GCornerNone);
      graphics_fill_rect(ctx, GRect(c.x + 2, c.y - 6, 4, 13), 0, GCornerNone);
      break;
    case IC_CLOSE: ln(ctx, c, -6, -6, 6, 6); ln(ctx, c, -6, 6, 6, -6); break;
    default: break;
  }
}

void theme_draw_bar(GContext *ctx, GRect b, Icon up, Icon select, Icon down) {
  int x = b.size.w - BAR_W;
  graphics_context_set_fill_color(ctx, T.bar);
  graphics_fill_rect(ctx, GRect(x, 0, BAR_W, b.size.h), 0, GCornerNone);
  const Icon icons[3] = {up, select, down};
  for (int i = 0; i < 3; i++) theme_draw_icon(ctx, GPoint(x + BAR_W / 2, b.size.h * (2 * i + 1) / 6), icons[i], T.bar_icon);
}
