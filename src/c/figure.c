#include "figure.h"
#include "theme.h"
#include "store.h"
// L'interpolation entre images clés vient de l'idée de figure.c de "Grease the Groove"
// (MIT, (c) 2026 João Faraco), étendue à deux bras et deux jambes indépendants.
// Les six personnages sont propres à Workout builder. config/figures.js dessine les mêmes pour le
// téléphone : garder les deux fichiers identiques, forme par forme.

typedef struct { int32_t x, y; } V;  // positions en 1/16 de pixel, directions sur 256
static V J[FIG_COORDS / 2];          // articulations, dans l'ordre de exercises.h
static GContext *C;
static int s_k;                      // taille du personnage : pixels par unité, sur 256
static int s_ox, s_oh;               // largeur des épaules et des hanches vues de face
static bool s_front;

#define HEX(c) GColorFromHEX(c)
#define SKIN HEX(0xFFAA55)

static int W(int tenths) { return tenths * s_k / 160; }  // dixièmes d'unité -> 1/16 de pixel
static int px(int w) { return (w + 8) >> 4; }
static GPoint P(V v) { return GPoint(px(v.x), px(v.y)); }
static int32_t root(uint32_t n) {
  uint32_t r = 0, b = 1u << 30;
  while (b > n) b >>= 2;
  for (; b; b >>= 2) {
    if (n >= r + b) { n -= r + b; r = (r >> 1) + b; } else r >>= 1;
  }
  return r;
}
static V dir(V a, V b) {
  int32_t dx = b.x - a.x, dy = b.y - a.y, l = root(dx * dx + dy * dy);
  return l ? (V){dx * 256 / l, dy * 256 / l} : (V){0, 0};
}
static int32_t dist(V a, V b) { int32_t dx = b.x - a.x, dy = b.y - a.y; return root(dx * dx + dy * dy); }
static V add(V p, V u, int along, V v, int across) {  // distances en dixièmes d'unité
  int a = W(along), b = W(across);
  return (V){p.x + (u.x * a + v.x * b) / 256, p.y + (u.y * a + v.y * b) / 256};
}
static V along(V p, V u, int d) { return add(p, u, d, u, 0); }
static V mix(V a, V b, int pct) { return (V){a.x + (b.x - a.x) * pct / 100, a.y + (b.y - a.y) * pct / 100}; }

static void line(V a, V b, int w, GColor c) {
  graphics_context_set_stroke_color(C, c);
  int p = px(W(w));
  graphics_context_set_stroke_width(C, p < 1 ? 1 : p);
  graphics_draw_line(C, P(a), P(b));
}
static void disc_px(V a, int r16, GColor c) {
  graphics_context_set_fill_color(C, c);
  graphics_fill_circle(C, P(a), px(r16));
}
static void disc(V a, int r, GColor c) { disc_px(a, W(r), c); }
static void quad(V a, V b, V c, V d, GColor color) {
  GPoint pts[4] = {P(a), P(b), P(c), P(d)};
  GPath path = {.num_points = 4, .points = pts};
  graphics_context_set_fill_color(C, color);
  gpath_draw_filled(C, &path);
}
// Membre plus épais d'un bout que de l'autre, aux extrémités rondes.
static void taper(V a, V b, int wa, int wb, GColor c) {
  V u = dir(a, b), n = {-u.y, u.x};
  quad(add(a, u, 0, n, wa / 2), add(b, u, 0, n, wb / 2), add(b, u, 0, n, -wb / 2), add(a, u, 0, n, -wa / 2), c);
  disc_px(a, W(wa) / 2, c);
  disc_px(b, W(wb) / 2, c);
}
static int sign(int v) { return v > 0 ? 1 : v < 0 ? -1 : 0; }
static V shoulder(int b) {
  V v = J[1];
  if (s_front) { v.x += s_ox * sign(J[b].x - v.x); v.y += 16; }
  return v;
}
static V hip(int b) {
  V v = J[2];
  if (s_front) { int s = sign(J[b + 2].x - v.x); v.x += s_oh * (s ? s : b > 5 ? 1 : -1); }
  return v;
}

/* ---- athlètes */
static void face(GColor hair) {
  V h = dir(J[1], J[0]), v = {-h.y, h.x}, o = J[0];
  disc(add(o, h, 15, v, s_front ? 0 : -15), 75, hair);
  disc(s_front ? along(o, h, -15) : add(o, h, -10, v, 15), 60, SKIN);
  if (!s_front) disc(add(o, h, -10, v, 75), 15, SKIN);
}
typedef struct { GColor skin, top, leg, shoe; } Wear;

static void man_leg(int b, const Wear *w) {
  V h = hip(b);
  taper(h, J[b + 2], 90, 70, w->skin);
  taper(J[b + 2], J[b + 3], 70, 45, w->skin);
  taper(h, mix(h, J[b + 2], 62), 100, 90, w->leg);
  line(J[b + 3], J[b + 4], 50, w->shoe);
}
static void man_arm(int b, const Wear *w) {
  V a = shoulder(b);
  taper(a, J[b], 60, 50, w->skin);
  taper(J[b], J[b + 1], 50, 40, w->skin);
  taper(a, mix(a, J[b], 45), 70, 65, w->top);
  disc(J[b + 1], 27, w->skin);
}
static void man(bool day) {
  Wear n = {SKIN, HEX(0xFF5500), HEX(0x0055AA), day ? HEX(0x555555) : GColorWhite};
  Wear f = {HEX(0xAA5500), HEX(0xAA0000), day ? HEX(0x000055) : HEX(0x0055AA), HEX(0xAAAAAA)};
  if (s_front) f = n;
  man_arm(8, &f); man_leg(8, &f); man_leg(3, &n);
  line(J[1], mix(J[1], J[0], 60), 50, SKIN);
  taper(along(J[1], dir(J[1], J[2]), 20), J[2], s_front ? 140 : 110, 90, n.top);
  if (s_front) man_arm(3, &n);
  face(day ? HEX(0x550000) : HEX(0xAA5500));
  if (!s_front) man_arm(3, &n);
}

static void woman_leg(int b, const Wear *w) {
  taper(hip(b), J[b + 2], 100, 70, w->leg);
  taper(J[b + 2], J[b + 3], 70, 45, w->leg);
  line(J[b + 3], J[b + 4], 50, w->shoe);
}
static void woman_arm(int b, const Wear *w) {
  taper(shoulder(b), J[b], 50, 40, w->skin);
  taper(J[b], J[b + 1], 40, 35, w->skin);
  disc(J[b + 1], 25, w->skin);
}
static void woman(bool day) {
  GColor violet = HEX(0xAA55FF), indigo = HEX(0x5500AA), hair = day ? HEX(0x550000) : HEX(0xAA5500);
  Wear n = {SKIN, HEX(0xFF0055), day ? indigo : violet, day ? HEX(0x555555) : GColorWhite};
  Wear f = {HEX(0xAA5500), HEX(0xAA0055), day ? violet : indigo, HEX(0xAAAAAA)};
  if (s_front) f = n;
  woman_arm(8, &f); woman_leg(8, &f); woman_leg(3, &n);
  V u = dir(J[1], J[2]), m = mix(J[1], J[2], 62);
  line(J[1], mix(J[1], J[0], 60), 40, SKIN);
  taper(m, J[2], 70, 90, SKIN);
  taper(mix(J[1], J[2], 90), J[2], 85, 100, n.leg);
  taper(along(J[1], u, 20), m, s_front ? 120 : 90, 75, n.top);
  if (s_front) woman_arm(3, &n);
  V h = dir(J[1], J[0]), v = {-h.y, h.x}, down = {0, 256};   // la queue de cheval pend toujours vers le bas
  V a = add(J[0], h, 30, v, -60), b = add(a, v, -50, down, 30), c = add(b, v, -10, down, 90);
  line(a, b, 40, hair);
  taper(b, c, 50, 20, hair);
  face(hair);
  disc(a, 16, n.top);
  if (!s_front) woman_arm(3, &n);
}

/* ---- pictogramme */
static void picto_limb(int b, GColor c) {
  line(shoulder(b), J[b], 70, c); line(J[b], J[b + 1], 60, c);
  line(hip(b), J[b + 2], 90, c); line(J[b + 2], J[b + 3], 70, c); line(J[b + 3], J[b + 4], 50, c);
}
static void picto(bool day) {
  GColor c = day ? HEX(0x0055AA) : HEX(0x55FFFF), f = day ? HEX(0x55AAFF) : HEX(0x00AAAA);
  picto_limb(8, s_front ? c : f);
  picto_limb(3, c);
  taper(s_front ? along(J[1], dir(J[1], J[2]), 40) : J[1], J[2], s_front ? 190 : 110, s_front ? 140 : 90, c);
  disc(along(J[0], dir(J[1], J[0]), 20), 65, c);
}

/* ---- mannequin de dessin */
static void wood(V a, V b, int wa, int wb, GColor c) {  // un segment en fuseau, séparé de ses voisins
  V u = dir(a, b);
  int gap = W(30), fifth = dist(a, b) / 5;
  if (gap > fifth) gap = fifth;
  V p = {a.x + u.x * gap / 256, a.y + u.y * gap / 256}, q = {b.x - u.x * gap / 256, b.y - u.y * gap / 256};
  V m = mix(p, q, 40);
  taper(p, m, wa * 6 / 10, wa, c);
  taper(m, q, wa, wb, c);
}
static void wood_limb(int b, GColor c, GColor joint) {
  wood(shoulder(b), J[b], 65, 40, c); wood(J[b], J[b + 1], 55, 30, c);
  wood(hip(b), J[b + 2], 90, 50, c); wood(J[b + 2], J[b + 3], 70, 35, c);
  line(J[b + 3], J[b + 4], 45, c);
  disc(J[b], 24, joint); disc(J[b + 2], 24, joint); disc(J[b + 1], 24, c);
}
static void mannequin(bool day) {
  GColor c = day ? HEX(0xAA5500) : SKIN, f = day ? SKIN : HEX(0xAA5500), joint = day ? HEX(0x550000) : HEX(0xFFFFAA);
  wood_limb(8, s_front ? c : f, joint);
  V u = dir(J[1], J[2]), m = mix(J[1], J[2], 55), h = dir(J[1], J[0]);
  taper(along(J[1], u, 30), m, s_front ? 140 : 120, 80, c);
  taper(along(J[2], u, -30), J[2], 90, 100, c);
  disc(along(m, u, 15), 30, joint);
  wood_limb(3, c, joint);
  disc(J[1], 26, joint);
  taper(along(J[0], h, -25), along(J[0], h, 25), 90, 120, c);
}

/* ---- robot */
static void robot_limb(int b, GColor metal, GColor paint) {
  line(shoulder(b), J[b], 40, metal); line(J[b], J[b + 1], 60, paint);
  line(hip(b), J[b + 2], 50, metal); line(J[b + 2], J[b + 3], 80, paint); line(J[b + 3], J[b + 4], 60, metal);
  disc(J[b], 28, metal); disc(J[b + 2], 34, metal);
}
static void plate(V o, V u, V v, int u0, int u1, int v0, int v1, GColor c) {
  quad(add(o, u, u0, v, v0), add(o, u, u1, v, v0), add(o, u, u1, v, v1), add(o, u, u0, v, v1), c);
}
static void robot(bool day) {
  GColor metal = day ? HEX(0x555555) : HEX(0xAAAAAA), dark = day ? HEX(0xAAAAAA) : HEX(0x555555);
  GColor paint = day ? HEX(0x0055AA) : HEX(0x55AAFF), far = day ? HEX(0x55AAFF) : HEX(0x0055AA), light = HEX(0xFFAA00);
  robot_limb(8, s_front ? metal : dark, s_front ? paint : far);
  V u = dir(J[2], J[1]), n = {-u.y, u.x};
  int w = s_front ? 90 : 70, l = dist(J[1], J[2]) * 160 / s_k;
  plate(J[2], u, n, -40, 60, w * 7 / 10, -w * 7 / 10, metal);
  if (s_front) robot_limb(3, metal, paint);
  plate(J[2], u, n, 60, l + 30, w, -w, paint);
  disc(add(J[2], u, l * 66 / 100, n, s_front ? -30 : -20), 24, light);
  V h = dir(J[1], J[0]), v = {-h.y, h.x}, o = J[0];
  line(along(o, h, 60), along(o, h, 110), 20, metal);
  disc(along(o, h, 115), 22, HEX(0xFF5500));
  plate(o, h, v, -60, 70, -75, 75, metal);
  plate(o, h, v, -10, 40, s_front ? -50 : 0, s_front ? 50 : 75, GColorBlack);
  if (s_front) {
    disc(add(o, h, 15, v, -26), 16, light);
    disc(add(o, h, 15, v, 26), 16, light);
  } else {
    disc(add(o, h, 15, v, 40), 18, light);
    robot_limb(3, metal, paint);
  }
}

/* ---- gros nounours */
static void bear_limb(int b, GColor fur, GColor paw) {
  line(hip(b), J[b + 2], 140, fur); line(J[b + 2], J[b + 3], 120, fur); line(J[b + 3], J[b + 4], 90, fur);
  disc(J[b + 4], 30, paw);
  line(shoulder(b), J[b], 100, fur); line(J[b], J[b + 1], 90, fur);
  disc(J[b + 1], 30, paw);
}
static void bear(bool day) {
  GColor fur = HEX(0xAA5500), far = HEX(0x550000), light = SKIN;
  V h = dir(J[1], J[0]), v = {-h.y, h.x}, o = along(J[0], h, 10), u = dir(J[1], J[2]), n = {u.y, -u.x};
  if (s_front) { bear_limb(8, fur, light); bear_limb(3, fur, light); } else bear_limb(8, far, fur);
  taper(along(J[1], u, 50), along(J[2], u, -30), 170, 220, fur);
  int q = s_front ? 0 : 45;
  taper(add(J[1], u, 90, n, q), add(J[2], u, -40, n, q), s_front ? 100 : 70, s_front ? 140 : 110, light);
  for (int z = -1; z <= (s_front ? 1 : -1); z += 2) {
    V ear = add(o, h, 80, v, z * (s_front ? 80 : 50));
    disc(ear, 40, fur); disc(ear, 20, light);
  }
  disc(o, 105, fur);
  if (s_front) {
    disc(along(o, h, -35), 45, light);
    disc(along(o, h, -20), 18, GColorBlack);
    disc(add(o, h, 25, v, -40), 14, GColorBlack);
    disc(add(o, h, 25, v, 40), 14, GColorBlack);
  } else {
    disc(add(o, h, -25, v, 80), 45, light);
    disc(add(o, h, -15, v, 115), 20, day ? GColorBlack : far);
    disc(add(o, h, 30, v, 50), 15, GColorBlack);
    bear_limb(3, fur, light);
  }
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
    J[k] = (V){box.origin.x * 16 + x * box.size.w / 400, box.origin.y * 16 + y * box.size.h / 400};
  }

  graphics_context_set_antialiased(ctx, true);
  graphics_context_set_stroke_color(ctx, T.faint);
  graphics_context_set_stroke_width(ctx, 3);
  for (int k = 0; k < e->n_props; k++) {
    const int8_t *p = e->props[k];
    graphics_draw_line(ctx,
        GPoint(box.origin.x + p[0] * box.size.w / 100, box.origin.y + p[1] * box.size.h / 100),
        GPoint(box.origin.x + p[2] * box.size.w / 100, box.origin.y + p[3] * box.size.h / 100));
  }
  C = ctx;
  s_k = e->head_r * box.size.w * 256 / 700;
  s_front = e->front;
  s_ox = W(60);
  s_oh = W(40);
  bool day = gcolor_equal(T.bg, GColorWhite);
  switch (g_settings.figure) {
    case workout_Figure_WOMAN: woman(day); break;
    case workout_Figure_PICTO: picto(day); break;
    case workout_Figure_MANNEQUIN: mannequin(day); break;
    case workout_Figure_ROBOT: robot(day); break;
    case workout_Figure_BEAR: bear(day); break;
    default: man(day); break;
  }
}
