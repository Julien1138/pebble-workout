#include "figure.h"
#include "theme.h"
// D'après l'idée de figure.c de "Grease the Groove" (MIT, (c) 2026 João Faraco),
// étendue à des images clés complètes avec deux bras et deux jambes indépendants.

static GPoint s_pt[FIG_COORDS / 2];

static void limb(GContext *ctx, int base) {
  graphics_draw_line(ctx, s_pt[1], s_pt[base]);
  graphics_draw_line(ctx, s_pt[base], s_pt[base + 1]);
  graphics_draw_line(ctx, s_pt[2], s_pt[base + 2]);
  graphics_draw_line(ctx, s_pt[base + 2], s_pt[base + 3]);
  graphics_draw_line(ctx, s_pt[base + 3], s_pt[base + 4]);
}

void figure_draw(GContext *ctx, GRect box, const Exercise *e, uint32_t elapsed_ms) {
  int i = 0, j = 0, t = 0;
  if (e->period_ms && e->n_frames > 1) {
    uint32_t u = (elapsed_ms % e->period_ms) * e->n_frames * 64 / e->period_ms;
    i = (u / 64) % e->n_frames;
    j = (i + 1) % e->n_frames;
    t = u % 64;
  }
  const int8_t *a = e->frames[i], *b = e->frames[j];
  for (int k = 0; k < FIG_COORDS / 2; k++) {
    int x = a[2 * k] * 64 + (b[2 * k] - a[2 * k]) * t;
    int y = a[2 * k + 1] * 64 + (b[2 * k + 1] - a[2 * k + 1]) * t;
    s_pt[k] = GPoint(box.origin.x + x * box.size.w / 6400, box.origin.y + y * box.size.h / 6400);
  }

  graphics_context_set_antialiased(ctx, true);
  graphics_context_set_stroke_color(ctx, T.faint);
  graphics_context_set_stroke_width(ctx, PBL_IF_BW_ELSE(1, 3));
  for (int k = 0; k < e->n_props; k++) {
    const int8_t *p = e->props[k];
    graphics_draw_line(ctx,
        GPoint(box.origin.x + p[0] * box.size.w / 100, box.origin.y + p[1] * box.size.h / 100),
        GPoint(box.origin.x + p[2] * box.size.w / 100, box.origin.y + p[3] * box.size.h / 100));
  }
  graphics_context_set_stroke_width(ctx, box.size.w < 70 ? 3 : 5);
  graphics_context_set_stroke_color(ctx, e->front ? T.fg : T.dim);
  limb(ctx, 8);
  graphics_context_set_stroke_color(ctx, T.fg);
  limb(ctx, 3);
  graphics_draw_line(ctx, s_pt[1], s_pt[2]);
  graphics_context_set_fill_color(ctx, PBL_IF_COLOR_ELSE(GColorOrange, T.fg));
  graphics_fill_circle(ctx, s_pt[0], e->head_r * box.size.w / 100);
}
