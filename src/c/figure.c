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
static int s_ox, s_oh;               // demi-largeur visible des épaules et des hanches
static int s_wide;                   // buste vu de profil (0) à vu de face (100)
static enum { SIDE, FRONT, BACK } s_view;
static bool s_day;
static int s_floor;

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
// Épaules et hanches s'écartent du buste, perpendiculairement à son axe.
static V aside(V v, int w) {
  V u = dir(J[2], J[1]);
  return (V){v.x + u.y * w / 256, v.y - u.x * w / 256};
}
static V shoulder(int b) { return aside(J[1], b > 5 ? -s_ox : s_ox); }
static V hip(int b) { return aside(J[2], b > 5 ? -s_oh : s_oh); }
static int wide(int side, int front) { return side + (front - side) * s_wide / 100; }

// Un personnage : ses deux bras (b = 3 ou 8), ses deux jambes, son buste et sa tête.
typedef struct {
  void (*arm)(int b, bool far);
  void (*leg)(int b, bool far);
  void (*body)(void);
  void (*head)(void);
} Style;

/* ---- athlètes */
static void face(GColor hair) {
  V h = dir(J[1], J[0]), v = {-h.y, h.x}, o = J[0];
  disc(add(o, h, 15, v, s_view == SIDE ? -15 : 0), 75, hair);
  if (s_view == BACK) return;
  disc(s_view == FRONT ? along(o, h, -15) : add(o, h, -10, v, 15), 60, SKIN);
  if (s_view == SIDE) disc(add(o, h, -10, v, 75), 15, SKIN);
}
typedef struct { GColor skin, top, leg, shoe; } Wear;

static Wear man_wear(bool far) {
  return far ? (Wear){HEX(0xAA5500), HEX(0xAA0000), s_day ? HEX(0x000055) : HEX(0x0055AA), HEX(0xAAAAAA)}
             : (Wear){SKIN, HEX(0xFF5500), HEX(0x0055AA), s_day ? HEX(0x555555) : GColorWhite};
}
static void man_leg(int b, bool far) {
  Wear c = man_wear(far), *w = &c;
  V h = hip(b);
  taper(h, J[b + 2], 90, 70, w->skin);
  taper(J[b + 2], J[b + 3], 70, 45, w->skin);
  taper(h, mix(h, J[b + 2], 62), 100, 90, w->leg);
  line(J[b + 3], J[b + 4], 50, w->shoe);
}
static void man_arm(int b, bool far) {
  Wear c = man_wear(far), *w = &c;
  V a = shoulder(b);
  taper(a, J[b], 60, 50, w->skin);
  taper(J[b], J[b + 1], 50, 40, w->skin);
  taper(a, mix(a, J[b], 45), 70, 65, w->top);
  disc(J[b + 1], 27, w->skin);
}
static void man_body(void) {
  line(J[1], mix(J[1], J[0], 60), 50, SKIN);
  taper(along(J[1], dir(J[1], J[2]), 20), J[2], wide(110, 140), 90, man_wear(false).top);
}
static void man_head(void) { face(s_day ? HEX(0x550000) : HEX(0xAA5500)); }

static Wear woman_wear(bool far) {
  GColor violet = HEX(0xAA55FF), indigo = HEX(0x5500AA);
  return far ? (Wear){HEX(0xAA5500), HEX(0xAA0055), s_day ? violet : indigo, HEX(0xAAAAAA)}
             : (Wear){SKIN, HEX(0xFF0055), s_day ? indigo : violet, s_day ? HEX(0x555555) : GColorWhite};
}
static void woman_leg(int b, bool far) {
  Wear c = woman_wear(far), *w = &c;
  taper(hip(b), J[b + 2], 100, 70, w->leg);
  taper(J[b + 2], J[b + 3], 70, 45, w->leg);
  line(J[b + 3], J[b + 4], 50, w->shoe);
}
static void woman_arm(int b, bool far) {
  Wear c = woman_wear(far), *w = &c;
  taper(shoulder(b), J[b], 50, 40, w->skin);
  taper(J[b], J[b + 1], 40, 35, w->skin);
  disc(J[b + 1], 25, w->skin);
}
static void woman_body(void) {
  Wear n = woman_wear(false);
  V u = dir(J[1], J[2]), m = mix(J[1], J[2], 62);
  line(J[1], mix(J[1], J[0], 60), 40, SKIN);
  taper(m, J[2], 70, 90, SKIN);
  taper(mix(J[1], J[2], 90), J[2], 85, 100, n.leg);
  taper(along(J[1], u, 20), m, wide(90, 120), 75, n.top);
}
static V above_floor(V v) { int y = s_floor - W(25); if (v.y > y) v.y = y; return v; }
static void woman_head(void) {
  GColor hair = s_day ? HEX(0x550000) : HEX(0xAA5500);
  V h = dir(J[1], J[0]), v = {-h.y, h.x}, down = {0, 256};   // la queue de cheval pend toujours vers le bas
  bool back = s_view == BACK;
  V a = add(J[0], h, 30, v, back ? 0 : -60);
  V b = back ? along(a, h, -50) : add(a, v, -50, down, 30), c = back ? along(a, h, -140) : add(b, v, -10, down, 90);
  b = above_floor(b); c = above_floor(c);
  if (back) face(hair);
  line(a, b, 40, hair);
  taper(b, c, 50, 20, hair);
  if (!back) face(hair);
  disc(a, 16, woman_wear(false).top);
}

/* ---- pictogramme */
static GColor picto_color(bool far) {
  return far ? (s_day ? HEX(0x55AAFF) : HEX(0x00AAAA)) : (s_day ? HEX(0x0055AA) : HEX(0x55FFFF));
}
static void picto_arm(int b, bool far) {
  GColor c = picto_color(far);
  line(shoulder(b), J[b], 70, c); line(J[b], J[b + 1], 60, c);
}
static void picto_leg(int b, bool far) {
  GColor c = picto_color(far);
  line(hip(b), J[b + 2], 90, c); line(J[b + 2], J[b + 3], 70, c); line(J[b + 3], J[b + 4], 50, c);
}
static void picto_body(void) { taper(along(J[1], dir(J[1], J[2]), wide(0, 40)), J[2], wide(110, 190), wide(90, 140), picto_color(false)); }
static void picto_head(void) { disc(along(J[0], dir(J[1], J[0]), 20), 65, picto_color(false)); }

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
static GColor wood_color(bool far) { return far != s_day ? HEX(0xAA5500) : SKIN; }
static GColor joint_color(void) { return s_day ? HEX(0x550000) : HEX(0xFFFFAA); }
static void wood_arm(int b, bool far) {
  GColor c = wood_color(far);
  wood(shoulder(b), J[b], 65, 40, c); wood(J[b], J[b + 1], 55, 30, c);
  disc(J[b], 24, joint_color()); disc(J[b + 1], 24, c);
}
static void wood_leg(int b, bool far) {
  GColor c = wood_color(far);
  wood(hip(b), J[b + 2], 90, 50, c); wood(J[b + 2], J[b + 3], 70, 35, c);
  line(J[b + 3], J[b + 4], 45, c);
  disc(J[b + 2], 24, joint_color());
}
static void wood_body(void) {
  GColor c = wood_color(false);
  V u = dir(J[1], J[2]), m = mix(J[1], J[2], 55);
  taper(along(J[1], u, 30), m, wide(120, 140), 80, c);
  taper(along(J[2], u, -30), J[2], 90, 100, c);
  disc(along(m, u, 15), 30, joint_color());
}
static void wood_head(void) {
  V h = dir(J[1], J[0]);
  disc(J[1], 26, joint_color());
  taper(along(J[0], h, -25), along(J[0], h, 25), 90, 120, wood_color(false));
}

/* ---- robot */
#define LIGHT HEX(0xFFAA00)
static GColor metal(bool far) { return far != s_day ? HEX(0x555555) : HEX(0xAAAAAA); }
static GColor paint(bool far) { return far != s_day ? HEX(0x0055AA) : HEX(0x55AAFF); }
static void robot_arm(int b, bool far) {
  line(shoulder(b), J[b], 40, metal(far)); line(J[b], J[b + 1], 60, paint(far));
  disc(J[b], 28, metal(far));
}
static void robot_leg(int b, bool far) {
  line(hip(b), J[b + 2], 50, metal(far)); line(J[b + 2], J[b + 3], 80, paint(far)); line(J[b + 3], J[b + 4], 60, metal(far));
  disc(J[b + 2], 34, metal(far));
}
static void plate(V o, V u, V v, int u0, int u1, int v0, int v1, GColor c) {
  quad(add(o, u, u0, v, v0), add(o, u, u1, v, v0), add(o, u, u1, v, v1), add(o, u, u0, v, v1), c);
}
static void robot_body(void) {
  V u = dir(J[2], J[1]), n = {-u.y, u.x};
  int w = wide(70, 90), l = dist(J[1], J[2]) * 160 / s_k;
  plate(J[2], u, n, -40, 60, w * 7 / 10, -w * 7 / 10, metal(false));
  plate(J[2], u, n, 60, l + 30, w, -w, paint(false));
  if (s_view != BACK) disc(add(J[2], u, l * 66 / 100, n, -wide(20, 30)), 24, LIGHT);
}
static void robot_head(void) {
  V h = dir(J[1], J[0]), v = {-h.y, h.x}, o = J[0];
  line(along(o, h, 60), along(o, h, 110), 20, metal(false));
  disc(along(o, h, 115), 22, HEX(0xFF5500));
  plate(o, h, v, -60, 70, -75, 75, metal(false));
  if (s_view == BACK) return;
  plate(o, h, v, -10, 40, s_view == FRONT ? -50 : 0, s_view == FRONT ? 50 : 75, GColorBlack);
  if (s_view == FRONT) {
    disc(add(o, h, 15, v, -26), 16, LIGHT);
    disc(add(o, h, 15, v, 26), 16, LIGHT);
  } else {
    disc(add(o, h, 15, v, 40), 18, LIGHT);
  }
}

/* ---- gros nounours */
#define FUR HEX(0xAA5500)
#define FUR_FAR HEX(0x550000)
static void bear_leg(int b, bool far) {
  GColor fur = far ? FUR_FAR : FUR;
  line(hip(b), J[b + 2], 140, fur); line(J[b + 2], J[b + 3], 120, fur); line(J[b + 3], J[b + 4], 90, fur);
  disc(J[b + 4], 30, far ? FUR : SKIN);
}
static void bear_arm(int b, bool far) {
  GColor fur = far ? FUR_FAR : FUR;
  line(shoulder(b), J[b], 100, fur); line(J[b], J[b + 1], 90, fur);
  disc(J[b + 1], 30, far ? FUR : SKIN);
}
static void bear_body(void) {
  V u = dir(J[1], J[2]), n = {u.y, -u.x};
  taper(along(J[1], u, 50), along(J[2], u, -30), 170, 220, FUR);
  if (s_view == BACK) return;
  int q = wide(45, 0);
  taper(add(J[1], u, 90, n, q), add(J[2], u, -40, n, q), wide(70, 100), wide(110, 140), SKIN);
}
static void bear_head(void) {
  V h = dir(J[1], J[0]), v = {-h.y, h.x}, o = along(J[0], h, 10);
  for (int z = -1; z <= (s_view == SIDE ? -1 : 1); z += 2) {
    V ear = add(o, h, 80, v, z * (s_view == SIDE ? 50 : 80));
    disc(ear, 40, FUR);
    if (s_view != BACK) disc(ear, 20, SKIN);
  }
  disc(o, 105, FUR);
  if (s_view == FRONT) {
    disc(along(o, h, -35), 45, SKIN);
    disc(along(o, h, -20), 18, GColorBlack);
    disc(add(o, h, 25, v, -40), 14, GColorBlack);
    disc(add(o, h, 25, v, 40), 14, GColorBlack);
  } else if (s_view == SIDE) {
    disc(add(o, h, -25, v, 80), 45, SKIN);
    disc(add(o, h, -15, v, 115), 20, s_day ? GColorBlack : FUR_FAR);
    disc(add(o, h, 30, v, 50), 15, GColorBlack);
  }
}

static const Style STYLES[] = {
  [workout_Figure_MAN] = {man_arm, man_leg, man_body, man_head},
  [workout_Figure_WOMAN] = {woman_arm, woman_leg, woman_body, woman_head},
  [workout_Figure_PICTO] = {picto_arm, picto_leg, picto_body, picto_head},
  [workout_Figure_MANNEQUIN] = {wood_arm, wood_leg, wood_body, wood_head},
  [workout_Figure_ROBOT] = {robot_arm, robot_leg, robot_body, robot_head},
  [workout_Figure_BEAR] = {bear_arm, bear_leg, bear_body, bear_head},
};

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
  s_day = gcolor_equal(T.bg, GColorWhite);
  s_floor = box.origin.y * 16 + box.size.h * 95 * 16 / 100;
  const Style *z = &STYLES[(unsigned)g_settings.figure < ARRAY_LENGTH(STYLES) ? g_settings.figure : 0];

  if (!e->turn) {
    bool front = e->front;
    s_view = front ? FRONT : SIDE;
    s_wide = front ? 100 : 0;
    s_ox = front ? W(60) : 0;
    s_oh = front ? W(40) : 0;
    z->arm(8, !front); z->leg(8, !front); z->leg(3, false);
    z->body();
    if (front) { z->arm(3, false); z->head(); } else { z->head(); z->arm(3, false); }
    return;
  }
  // Rotation du buste : vers nous les bras passent devant, à l'opposé ils passent derrière.
  int turn = e->turn[i] + (e->turn[j] - e->turn[i]) * t / 64;
  int32_t sine = sin_lookup(turn * TRIG_MAX_ANGLE / 360);
  s_view = turn > 30 ? FRONT : turn < -30 ? BACK : SIDE;
  s_wide = (sine < 0 ? -sine : sine) * 100 / TRIG_MAX_RATIO;
  s_ox = W(60) * sine / TRIG_MAX_RATIO;
  s_oh = 0;
  if (turn <= 20) z->arm(8, true);
  if (turn < -20) z->arm(3, false);
  z->leg(8, true); z->leg(3, false);
  z->body();
  z->head();
  if (turn > 20) z->arm(8, false);
  if (turn >= -20) z->arm(3, false);
}
