#include "session.h"
#include "codec.h"
#include "comm.h"
#include "figure.h"
#include "log_store.h"
#include "program.h"
#include "store.h"
#include "theme.h"

// #define MAQUETTE  // cœur et distance simulés, pour les captures d'écran seulement

#define FRAME_MS 80
#define RATE 25
#define HR_STALE_S 60
#define HR_ALERT_GAP_S 20
#define HR_LOG_S 5
#define RUN_LOG_S 10
#define NO_COUNTDOWN 0
#define ANNOUNCE_MS 10000  // l'annonce s'affiche au plus tard à ce moment avant la reprise
#define UNDO_MS 10000  // délai pour annuler un départ par erreur

typedef enum { PH_REST, PH_WORK, PH_SUMMARY } Phase;

static Window *s_window;
static Layer *s_layer;
static AppTimer *s_timer;
static Program s_prg;
static Cursor s_cur;       // série en cours, ou à venir pendant le repos
static Phase s_phase;
static bool s_final;       // plus rien après : on confirme seulement la dernière série
static bool s_paused;

static time_t s_t0_s;
static uint16_t s_t0_ms;
static uint32_t s_pause_start, s_pause_total;
static uint32_t s_phase_start;
static uint32_t s_rest_ms;  // NO_COUNTDOWN = attend un appui
static uint32_t s_last_sec;
static int s_last_cue;

static bool s_editable;     // la série précédente attend sa correction
static uint16_t s_done;
static Cursor s_prev;       // série à laquelle se rapporte la saisie
static bool s_entry;        // repos : saisie des répétitions, puis annonce de la suite
static bool s_auto_shown;   // l'annonce s'est déjà affichée seule pendant ce repos
static bool s_undo, s_undo_editable;  // la série vient d'un repos auquel on peut revenir
static uint32_t s_undo_start;
static uint8_t s_last_ex;
static uint16_t s_last_reps;

static uint8_t s_hr;
static uint32_t s_hr_at, s_hr_alert_at;
static uint32_t s_hr_sum, s_hr_n, s_set_hr_sum, s_set_hr_n;
static uint8_t s_hr_max, s_set_hr_max;
static bool s_accel;
static bool s_gps = true;  // maquette : la réception du GPS reste à écrire

static int32_t s_steps0, s_dist0;
static uint16_t s_set_steps, s_set_dist;
static uint32_t s_tot_dist, s_tot_reps, s_tot_ms;
static uint16_t s_tot_sets;

// ---------------------------------------------------------------- temps

static uint32_t s_wall;

static uint32_t wall_ms(void) {  // depuis le début, pauses comprises
  time_t s;
  uint16_t ms;
  time_ms(&s, &ms);
  int32_t w = (int32_t)(s - s_t0_s) * 1000 + (int32_t)ms - s_t0_ms;
  // time_ms() recule parfois de quelques centaines de ms : le chrono, lui, ne recule jamais.
  if (w > (int32_t)s_wall) s_wall = w;
  return s_wall;
}
static uint32_t now_ms(void) { return (s_paused ? s_pause_start : wall_ms()) - s_pause_total; }
static uint32_t phase_ms(void) { return now_ms() - s_phase_start; }
static uint16_t now_s(void) { return now_ms() / 1000; }

// ---------------------------------------------------------------- journal

static uint8_t s_rec[80 + CODEC_MAX_BYTES(RATE)];
static uint16_t s_rn;
static void r8(uint8_t v) { s_rec[s_rn++] = v; }
static void r16(uint16_t v) { r8(v); r8(v >> 8); }
static void r32(uint32_t v) { r16(v); r16(v >> 16); }
static void rstr(const char *s) {
  uint8_t n = strlen(s);
  r8(n);
  memcpy(s_rec + s_rn, s, n);
  s_rn += n;
}
static void rec(uint8_t type) { s_rn = 0; r8(type); }
static void rec_end(void) { log_write(s_rec, s_rn); }

static void commit_label(void) {
  if (!s_editable) return;
  s_editable = false;
  rec(LOG_LABEL); r16(s_done); rec_end();
  s_last_reps = s_done;
  s_tot_reps += s_done;
}

// ---------------------------------------------------------------- vibrations

static void vibe_short(void) { if (g_settings.vibrate) vibes_short_pulse(); }
static void vibe_long(void) { if (g_settings.vibrate) vibes_long_pulse(); }
static void vibe_double(void) { if (g_settings.vibrate) vibes_double_pulse(); }

// Impulsion à 3, 2, 1 seconde(s) de la fin.
static void countdown_cue(uint32_t left_ms) {
  int s = (left_ms + 999) / 1000;
  if (s == s_last_cue) return;
  s_last_cue = s;
  if (s >= 1 && s <= 3) vibe_short();
}

// ---------------------------------------------------------------- capteurs

static void accel_cb(AccelData *d, uint32_t n) {
  if (s_phase != PH_WORK || s_paused || !log_has_room_for_acc()) return;
  Acc3 a[RATE];
  if (n > RATE) n = RATE;
  if (!n) return;
  for (uint32_t i = 0; i < n; i++) a[i] = (Acc3){d[i].x, d[i].y, d[i].z};
  rec(LOG_ACC); r8(n); r8(RATE); r32(now_ms());
  s_rn += codec_encode(a, n, s_rec + s_rn);
  rec_end();
}

static void accel_set(bool on) {
  if (on == s_accel) return;
  s_accel = on;
  if (on) {
    accel_data_service_subscribe(RATE, accel_cb);
    accel_service_set_sampling_rate(ACCEL_SAMPLING_25HZ);
  } else {
    accel_data_service_unsubscribe();
  }
}

static void health_cb(HealthEventType e, void *ctx) {
  if (e != HealthEventHeartRateUpdate) return;
  HealthValue v = health_service_peek_current_value(HealthMetricHeartRateBPM);
  if (v < 25 || v > 240) return;
  s_hr = v;
  s_hr_at = wall_ms();
}

static bool hr_ok(void) { return s_hr && wall_ms() - s_hr_at < HR_STALE_S * 1000; }

static bool is_run(const Step *s) { return exercise_get(s->exercise)->cardio || s->mode == MODE_DIST; }

static void update_distance(void) {
#ifdef MAQUETTE
  s_set_dist = phase_ms() / 270;
  return;
#endif
  int32_t st = health_service_sum_today(HealthMetricStepCount) - s_steps0;
  int32_t di = health_service_sum_today(HealthMetricWalkedDistanceMeters) - s_dist0;
  // Les compteurs repartent de zéro à minuit : on garde alors la dernière valeur connue.
  if (st >= s_set_steps) s_set_steps = st;
  else s_steps0 = health_service_sum_today(HealthMetricStepCount) - s_set_steps;
  if (di >= s_set_dist) s_set_dist = di;
  else s_dist0 = health_service_sum_today(HealthMetricWalkedDistanceMeters) - s_set_dist;
}

// ---------------------------------------------------------------- déroulé

static void start_phase(Phase p) {
  s_phase = p;
  s_phase_start = now_ms();
  s_last_cue = -1;
}

static void enter_summary(uint8_t status) {
  commit_label();
  accel_set(false);
  s_tot_ms = now_ms();
  rec(LOG_END); r16(now_s()); r8(status); rec_end();
  log_close();
  health_service_set_heart_rate_sample_period(0);
  start_phase(PH_SUMMARY);
  comm_kick();
}

static void enter_rest(uint32_t ms) {
  s_rest_ms = ms;
  s_entry = s_editable;
  s_auto_shown = false;
  start_phase(PH_REST);
}

static void enter_work(void) {
  s_undo = s_phase == PH_REST;
  s_undo_editable = s_editable;
  s_undo_start = s_phase_start;
  commit_label();
  const Step *st = program_step(&s_prg, s_cur);
  const Block *b = &s_prg.blocks[s_cur.block];
  start_phase(PH_WORK);
  s_set_hr_sum = s_set_hr_n = s_set_hr_max = 0;
  s_set_steps = s_set_dist = 0;
  s_steps0 = health_service_sum_today(HealthMetricStepCount);
  s_dist0 = health_service_sum_today(HealthMetricWalkedDistanceMeters);
  rec(LOG_SET);
  r16(now_s()); r8(st->exercise); r8(st->mode); r16(program_target(&s_prg, s_cur));
  r8(s_cur.block); r8(s_cur.step); r8(s_cur.round + 1); r8(b->rounds); r8(st->weight); rstr(st->name);
  rec_end();
  // Une longue course remplirait la mémoire sans servir au comptage des répétitions.
  accel_set(g_settings.record && !is_run(st));
  vibe_long();
}

static bool can_undo(void) { return s_phase == PH_WORK && s_undo && phase_ms() < UNDO_MS; }

// Retour au repos comme s'il n'avait pas été quitté : le compte à rebours a continué,
// et les répétitions de la série précédente redeviennent modifiables.
static void undo_start(void) {
  accel_set(false);
  rec(LOG_CANCEL); rec_end();
  s_editable = s_undo_editable;
  s_entry = false;
  if (s_editable) s_tot_reps -= s_done;
  start_phase(PH_REST);
  if (s_rest_ms != NO_COUNTDOWN && now_ms() - s_undo_start + 3000 < s_rest_ms) s_phase_start = s_undo_start;
  else s_rest_ms = NO_COUNTDOWN;
}

static void finish_set(bool skipped) {
  const Step *st = program_step(&s_prg, s_cur);
  uint32_t ms = phase_ms();
  uint16_t target = program_target(&s_prg, s_cur);
  if (is_run(st)) update_distance();
  accel_set(false);
  switch (st->mode) {
    case MODE_REPS: s_done = target ? target : st->exercise == s_last_ex ? s_last_reps : 0; break;
    case MODE_DIST: s_done = s_set_dist; break;
    default: s_done = (ms + 500) / 1000; break;
  }
  if (st->mode == MODE_TIME && target && s_done > target) s_done = target;
  rec(LOG_SETEND);
  r16(now_s()); r16(skipped ? 0 : s_done); r16((ms + 500) / 1000);
  r8(s_set_hr_n ? s_set_hr_sum / s_set_hr_n : 0); r8(s_set_hr_max);
  r16(s_set_steps); r16(s_set_dist); r8(skipped);
  rec_end();
  s_tot_dist += s_set_dist;
  if (!skipped) s_tot_sets++;
  s_editable = st->mode == MODE_REPS && !skipped;
  s_last_ex = st->exercise;
  s_prev = s_cur;

  uint32_t rest = program_rest_after(&s_prg, s_cur) * 1000;
  if (!program_next(&s_prg, &s_cur)) {
    if (s_editable) {
      s_final = true;
      enter_rest(NO_COUNTDOWN);
    } else {
      enter_summary(0);
    }
    return;
  }
  bool run_next = is_run(program_step(&s_prg, s_cur));
  if (skipped || (!rest && (s_editable || !run_next))) rest = g_settings.prep_s * 1000;
  if (rest) enter_rest(rest);
  else enter_work();
}

static void second(void) {
  uint16_t t = now_s();
#ifdef MAQUETTE
  s_hr = 143 + t % 6;
  s_hr_at = wall_ms();
#endif
  if (hr_ok()) {
    s_hr_sum += s_hr; s_hr_n++;
    if (s_hr > s_hr_max) s_hr_max = s_hr;
    if (s_phase == PH_WORK) {
      s_set_hr_sum += s_hr; s_set_hr_n++;
      if (s_hr > s_set_hr_max) s_set_hr_max = s_hr;
    }
    if (t % HR_LOG_S == 0) { rec(LOG_HR); r16(t); r8(s_hr); rec_end(); }
    if (g_settings.hr_alert && s_hr >= g_settings.hr_alert &&
        (!s_hr_alert_at || wall_ms() - s_hr_alert_at > HR_ALERT_GAP_S * 1000)) {
      s_hr_alert_at = wall_ms();
      vibe_double();
    }
  }
  if (s_phase == PH_WORK && is_run(program_step(&s_prg, s_cur))) {
    update_distance();
    if (t % RUN_LOG_S == 0) { rec(LOG_RUN); r16(t); r16(s_set_steps); r16(s_set_dist); rec_end(); }
  }
  log_service();
  comm_kick();
}

static void frame(void *ctx) {
  s_timer = app_timer_register(s_paused || s_phase == PH_SUMMARY ? 500 : FRAME_MS, frame, NULL);
  if (!s_paused && s_phase != PH_SUMMARY) {
    if (now_ms() / 1000 != s_last_sec) {
      s_last_sec = now_ms() / 1000;
      second();
    }
    uint32_t e = phase_ms();
    if (s_phase == PH_REST && s_rest_ms != NO_COUNTDOWN) {
      if (e >= s_rest_ms) {
        if (g_settings.auto_start) enter_work();
        else { vibe_double(); s_rest_ms = NO_COUNTDOWN; }
      } else {
        uint32_t left = s_rest_ms - e, limit = s_rest_ms / 2 < ANNOUNCE_MS ? s_rest_ms / 2 : ANNOUNCE_MS;
        if (s_entry && !s_auto_shown && left <= limit) s_entry = false;  // le nombre affiché est retenu
        if (left <= limit) s_auto_shown = true;
        countdown_cue(left);
      }
    } else if (s_phase == PH_WORK) {
      const Step *st = program_step(&s_prg, s_cur);
      uint32_t target = program_target(&s_prg, s_cur);
      if (st->mode == MODE_TIME && target) {
        if (e >= target * 1000) { vibe_double(); finish_set(false); }
        else countdown_cue(target * 1000 - e);
      } else if (st->mode == MODE_DIST && target && s_set_dist >= target) {
        vibe_double();
        finish_set(false);
      }
    }
  }
  layer_mark_dirty(s_layer);
}

static void set_paused(bool p) {
  if (p == s_paused) return;
  if (p) {
    s_pause_start = wall_ms();
    s_paused = true;
  } else {
    s_pause_total += wall_ms() - s_pause_start;
    s_paused = false;
  }
}

static void skip(void) {
  if (s_phase == PH_WORK) { finish_set(true); return; }
  commit_label();
  if (s_final || !program_next(&s_prg, &s_cur)) enter_summary(0);
  else enter_rest(g_settings.prep_s * 1000);
}

// ---------------------------------------------------------------- dessin

static void text(GContext *ctx, const char *s, const char *font, int y, int h, int x, int w, GTextAlignment a, GColor c) {
  graphics_context_set_text_color(ctx, c);
  graphics_draw_text(ctx, s, fonts_get_system_font(font), GRect(x, y, w, h), GTextOverflowModeTrailingEllipsis, a, NULL);
}

static void fmt_time(char *b, size_t n, uint32_t s) {
  if (s >= 3600) snprintf(b, n, "%d:%02d:%02d", (int)(s / 3600), (int)(s / 60 % 60), (int)(s % 60));
  else snprintf(b, n, "%d:%02d", (int)(s / 60), (int)(s % 60));
}

static void fmt_dist(char *b, size_t n, uint32_t m) {
  if (m < 1000) snprintf(b, n, "%d m", (int)m);
  else snprintf(b, n, "%d,%02d km", (int)(m / 1000), (int)(m % 1000 / 10));
}

static void fmt_target(char *b, size_t n, const Step *s, uint16_t t) {
  switch (s->mode) {
    case MODE_REPS: if (t) snprintf(b, n, "x%d", t); else strncpy(b, "max", n); break;
    case MODE_TIME: fmt_time(b, n, t); break;
    case MODE_DIST: fmt_dist(b, n, t); break;
    default: strncpy(b, "libre", n); break;
  }
}

static const char *step_name(const Step *s) { return s->name[0] ? s->name : exercise_get(s->exercise)->name; }

static GColor zone_color(void) {
  int pct = s_hr * 100 / (g_settings.hr_max ? g_settings.hr_max : 190);
  return pct < 60 ? T.dim : pct < 70 ? T.cool : pct < 80 ? T.ok
       : pct < 90 ? T.accent : T.bad;
}

#if defined(PBL_PLATFORM_EMERY) || defined(PBL_PLATFORM_DIORITE)
#define HAS_HR 1  // les autres modèles n'ont pas de capteur cardiaque
#else
#define HAS_HR 0
#endif

// Mise en page de chaque modèle. CX/CW : colonne à droite de la figure.
#if defined(PBL_ROUND)
#define F_NAME FONT_KEY_GOTHIC_28_BOLD
#define F_SUB FONT_KEY_GOTHIC_18
#define F_LIST FONT_KEY_GOTHIC_24
#define F_LISTB FONT_KEY_GOTHIC_24_BOLD
#define F_GOAL FONT_KEY_BITHAM_42_BOLD
#define F_CLOCK FONT_KEY_LECO_42_NUMBERS
#define F_ENTRY FONT_KEY_LECO_60_NUMBERS_AM_PM
#define F_READY FONT_KEY_GOTHIC_28_BOLD
#define F_HR FONT_KEY_GOTHIC_28_BOLD
enum { X0 = 44, INSET = 24, PAUSE_X = 13, PAUSE_Y = 130,
       W_NAME = 20, W_SUB = 50, W_FIG = 78, W_FIG_S = 100, W_GOAL = 96, W_HR = 0, W_CLOCK = 178, W_FOOT = 228,
       C_FIG = 84, C_FIG_S = 80, C_DIST = 88, C_PACE = 120, C_CLOCK = 168, C_FOOT = 214,
       R_CLOCK = 20, R_NAME = 74, R_NUM = 104, R_NOTE = 176, N_LABEL = 65, N_NAME = 80, N_FIG = 112, N_FIG_S = 90, N_GOAL = 128, R_FOOT = 206,
       S_TITLE = 24, S_Y = 66, S_DY = 30, NOTE_H = 24 };
#elif defined(PBL_PLATFORM_DIORITE) || defined(PBL_PLATFORM_FLINT)
#define F_NAME FONT_KEY_GOTHIC_18_BOLD
#define F_SUB FONT_KEY_GOTHIC_14
#define F_LIST FONT_KEY_GOTHIC_18
#define F_LISTB FONT_KEY_GOTHIC_18_BOLD
#define F_GOAL FONT_KEY_BITHAM_30_BLACK
#define F_CLOCK FONT_KEY_LECO_32_BOLD_NUMBERS
#define F_ENTRY FONT_KEY_LECO_42_NUMBERS
#define F_READY FONT_KEY_GOTHIC_28_BOLD
#define F_HR FONT_KEY_GOTHIC_18_BOLD
enum { X0 = 0, INSET = 0, PAUSE_X = 8, PAUSE_Y = 11,
       W_NAME = -2, W_SUB = 17, W_FIG = 36, W_FIG_S = 72, W_GOAL = 40, W_HR = 80, W_CLOCK = 112, W_FOOT = 149,
       C_FIG = 38, C_FIG_S = 56, C_DIST = 32, C_PACE = 52, C_CLOCK = 96, C_FOOT = 134,
       R_CLOCK = -2, R_NAME = 36, R_NUM = 58, R_NOTE = 106, N_LABEL = 31, N_NAME = 43, N_FIG = 70, N_FIG_S = 68, N_GOAL = 80, R_FOOT = 146,
       S_TITLE = 0, S_Y = 28, S_DY = 22, NOTE_H = 18 };
#else
#define F_NAME FONT_KEY_GOTHIC_24_BOLD
#define F_SUB FONT_KEY_GOTHIC_18
#define F_LIST FONT_KEY_GOTHIC_24
#define F_LISTB FONT_KEY_GOTHIC_24_BOLD
#define F_GOAL FONT_KEY_BITHAM_30_BLACK
#define F_CLOCK FONT_KEY_LECO_42_NUMBERS
#define F_ENTRY FONT_KEY_LECO_60_NUMBERS_AM_PM
#define F_READY FONT_KEY_GOTHIC_28_BOLD
#define F_HR FONT_KEY_GOTHIC_28_BOLD
enum { X0 = 2, INSET = 0, PAUSE_X = 11, PAUSE_Y = 14,
       W_NAME = -3, W_SUB = 23, W_FIG = 48, W_FIG_S = 100, W_GOAL = 62, W_HR = 106, W_CLOCK = 152, W_FOOT = 203,
       C_FIG = 50, C_FIG_S = 78, C_DIST = 43, C_PACE = 72, C_CLOCK = 134, C_FOOT = 180,
       R_CLOCK = -1, R_NAME = 50, R_NUM = 76, R_NOTE = 146, N_LABEL = 44, N_NAME = 60, N_FIG = 92, N_FIG_S = 96, N_GOAL = 114, R_FOOT = 194,
       S_TITLE = 2, S_Y = 40, S_DY = 28, NOTE_H = 22 };
#endif

static void draw_hr(GContext *ctx, int x, int y) {
  if (!HAS_HR) return;
  char b[8];
  GColor c = T.faint;
  strcpy(b, "--");
  if (hr_ok()) { snprintf(b, sizeof b, "%d", s_hr); c = zone_color(); }
  graphics_context_set_fill_color(ctx, c);
#ifdef PBL_PLATFORM_DIORITE
  graphics_fill_circle(ctx, GPoint(x + 3, y + 8), 3);
  graphics_fill_circle(ctx, GPoint(x + 8, y + 8), 3);
  for (int i = 0; i < 6; i++) graphics_fill_rect(ctx, GRect(x + i, y + 9 + i, 12 - 2 * i, 1), 0, GCornerNone);
  text(ctx, b, F_HR, y - 2, 22, x + 15, 36, GTextAlignmentLeft, c);
#else
  graphics_fill_circle(ctx, GPoint(x + 5, y + 13), 5);
  graphics_fill_circle(ctx, GPoint(x + 13, y + 13), 5);
  for (int i = 0; i < 9; i++) graphics_fill_rect(ctx, GRect(x + 1 + i, y + 15 + i, 17 - 2 * i, 1), 0, GCornerNone);
  text(ctx, b, F_HR, y - 5, 32, x + 23, 50, GTextAlignmentLeft, c);
#endif
}

static void draw_position(GContext *ctx, Cursor cur, int y, int x, int w) {
  char b[40];
  const Block *bl = &s_prg.blocks[cur.block];
  const Step *s = program_step(&s_prg, cur);
  int n = snprintf(b, sizeof b, "%s %d/%d", bl->n_steps > 1 ? "Tour" : "Série", cur.round + 1, bl->rounds);
  if (s->weight) snprintf(b + n, sizeof b - n, "  +%d%s kg", s->weight / 2, s->weight & 1 ? ",5" : "");
  text(ctx, b, F_SUB, y, 22, x, w, GTextAlignmentCenter, T.dim);
}

// Le titre laisse la place à l'icône de pause sur les écrans carrés.
static void draw_name(GContext *ctx, const Step *s, int y, int w) {
  int m = PBL_IF_ROUND_ELSE(y < 60 ? 42 : 34, y < 20 ? 2 * PAUSE_X : 4);
  text(ctx, step_name(s), F_NAME, y, 34, m, w - m - PBL_IF_ROUND_ELSE(m, 4), GTextAlignmentCenter, T.fg);
}

static void draw_work(GContext *ctx, int w, int h) {
  char b[24], tg[16];
  const Step *s = program_step(&s_prg, s_cur);
  uint16_t target = program_target(&s_prg, s_cur);
  uint32_t e = phase_ms();
  bool run = is_run(s);
  draw_name(ctx, s, W_NAME, w);
  draw_position(ctx, s_cur, W_SUB, INSET, w - 2 * INSET);
  fmt_target(tg, sizeof tg, s, target);

  int fig = run ? C_FIG_S : W_FIG_S;
  figure_draw(ctx, GRect(X0, run ? C_FIG : W_FIG, fig, fig), exercise_get(s->exercise), e);
  int cx = X0 + fig + 4, cw = w - cx;
  if (run) {
    fmt_dist(b, sizeof b, s_set_dist);
    text(ctx, b, F_HR, C_DIST, 32, cx, cw, GTextAlignmentLeft, T.fg);
    if (s_set_dist >= 100) {
      uint32_t p = e / s_set_dist;  // ms par mètre = s par km
      snprintf(b, sizeof b, "%d:%02d /km", (int)(p / 60), (int)(p % 60));
    } else {
      strcpy(b, "-:-- /km");
    }
    text(ctx, b, F_LIST, C_PACE, 28, cx, cw, GTextAlignmentLeft, T.dim);
    draw_hr(ctx, cx, C_PACE + PBL_IF_BW_ELSE(20, 29));
  } else {
    if (s->mode == MODE_REPS)
      text(ctx, tg, F_GOAL, W_GOAL, 48, cx - 4, cw + 4, GTextAlignmentCenter, T.accent);
    draw_hr(ctx, cx + PBL_IF_BW_ELSE(4, 2), W_HR);
  }

  uint32_t shown = s->mode == MODE_TIME && target ? target - (e / 1000 < target ? e / 1000 : target) : e / 1000;
  fmt_time(b, sizeof b, shown);
  text(ctx, b, F_CLOCK, run ? C_CLOCK : W_CLOCK, 48, 0, w, GTextAlignmentCenter, T.fg);
  if (run) {
    char l[40];  // d'où vient la distance : GPS du téléphone, sinon podomètre
    snprintf(l, sizeof l, "%s - %s%s", s_gps ? "GPS" : "Pas", target ? "but " : "libre", target ? tg : "");
    text(ctx, l, F_SUB, C_FOOT, NOTE_H, 0, w, GTextAlignmentCenter, T.dim);
    if (target) {
      uint32_t done = s->mode == MODE_DIST ? s_set_dist : e / 1000;
      if (done > target) done = target;
      int bx = 10 + PBL_IF_ROUND_ELSE(70, 0), bw = w - 2 * bx, by = PBL_IF_ROUND_ELSE(h - 18, h - PBL_IF_BW_ELSE(12, 20));
      graphics_context_set_fill_color(ctx, T.faint);
      graphics_fill_rect(ctx, GRect(bx, by, bw, 6), 2, GCornersAll);
#ifdef PBL_BW
      graphics_context_set_fill_color(ctx, T.bg);
      graphics_fill_rect(ctx, GRect(bx + 1, by + 1, bw - 2, 4), 0, GCornerNone);
#endif
      graphics_context_set_fill_color(ctx, T.accent);
      graphics_fill_rect(ctx, GRect(bx, by, bw * done / target, 6), 2, GCornersAll);
    }
  } else if (can_undo()) {
    text(ctx, "Annuler : haut", F_SUB, W_FOOT, NOTE_H, 0, w, GTextAlignmentCenter, T.dim);
  }
}

// Le chrono de repos garde la même place sur les deux écrans.
static void draw_rest_clock(GContext *ctx, int w) {
  char b[16];
  if (s_rest_ms == NO_COUNTDOWN) {
    if (!s_final) text(ctx, "Prêt ?", F_READY, R_CLOCK + 4, 36, 0, w, GTextAlignmentCenter, T.ok);
    return;
  }
  uint32_t e = phase_ms(), left = e < s_rest_ms ? (s_rest_ms - e + 999) / 1000 : 0;
  fmt_time(b, sizeof b, left);
  text(ctx, b, F_CLOCK, R_CLOCK, 48, 0, w, GTextAlignmentCenter, left <= 3 ? T.bad : T.ok);
}

static void draw_foot(GContext *ctx, Cursor cur, int w) {
  int hr = HAS_HR ? PBL_IF_BW_ELSE(46, 66) : 0;
  draw_position(ctx, cur, R_FOOT, INSET, w - hr - 2 * INSET);
  draw_hr(ctx, w - hr, R_FOOT - 2);
}

static void draw_entry(GContext *ctx, int w, int h) {  // 1er écran de repos : répétitions faites
  char b[32];
  const Step *s = program_step(&s_prg, s_prev);
  uint16_t target = program_target(&s_prg, s_prev);
  if (s_final) text(ctx, "Dernière série", F_LISTB, R_CLOCK + PBL_IF_ROUND_ELSE(14, 8), 30, 0, w, GTextAlignmentCenter, T.ok);
  draw_rest_clock(ctx, w);
  draw_name(ctx, s, R_NAME, w);
  snprintf(b, sizeof b, "%d", s_done);
  text(ctx, b, F_ENTRY, R_NUM, 66, 0, w, GTextAlignmentCenter, T.accent);
  if (target) snprintf(b, sizeof b, "faites sur %d", target);
  else strcpy(b, "répétitions faites");
  text(ctx, b, F_LIST, R_NOTE, 28, 0, w, GTextAlignmentCenter, T.dim);
  draw_foot(ctx, s_prev, w);
}

static void draw_next(GContext *ctx, int w, int h) {  // 2e écran : exercice suivant
  char tg[16];
  draw_rest_clock(ctx, w);
  const Step *s = program_step(&s_prg, s_cur);
  fmt_target(tg, sizeof tg, s, program_target(&s_prg, s_cur));
  text(ctx, "À venir", F_SUB, N_LABEL, 22, 0, w, GTextAlignmentCenter, T.dim);
  draw_name(ctx, s, N_NAME, w);
  figure_draw(ctx, GRect(X0, N_FIG, N_FIG_S, N_FIG_S), exercise_get(s->exercise), phase_ms());
  int cx = X0 + N_FIG_S;
  text(ctx, tg, strlen(tg) > 4 ? F_NAME : F_GOAL, N_GOAL, 48, cx, w - cx, GTextAlignmentCenter, T.accent);
  draw_foot(ctx, s_cur, w);
}

static void line(GContext *ctx, int y, int w, const char *label, const char *value) {
  int m = PBL_IF_ROUND_ELSE(34, PBL_IF_BW_ELSE(5, 8));
  text(ctx, label, F_LIST, y, 28, m, w - 2 * m, GTextAlignmentLeft, T.dim);
  text(ctx, value, F_LISTB, y, 28, m, w - 2 * m, GTextAlignmentRight, T.fg);
}

static void draw_summary(GContext *ctx, int w, int h) {
  char b[40];
  text(ctx, "Séance terminée", F_LISTB, S_TITLE, 30, 0, w, GTextAlignmentCenter, T.accent);
  int y = S_Y;
  fmt_time(b, sizeof b, s_tot_ms / 1000); line(ctx, y, w, "Durée", b); y += S_DY;
  snprintf(b, sizeof b, "%d", s_tot_sets); line(ctx, y, w, "Séries", b); y += S_DY;
  if (s_tot_reps) { snprintf(b, sizeof b, "%d", (int)s_tot_reps); line(ctx, y, w, "Répétitions", b); y += S_DY; }
  if (s_tot_dist) { fmt_dist(b, sizeof b, s_tot_dist); line(ctx, y, w, "Distance", b); y += S_DY; }
  if (HAS_HR && s_hr_n) {
    snprintf(b, sizeof b, "%d / %d", (int)(s_hr_sum / s_hr_n), s_hr_max);
    line(ctx, y, w, "Cœur", b);
  }
  if (log_pending()) snprintf(b, sizeof b, "Envoi... %d", log_pending());
  else strcpy(b, "Reçu au téléphone");
  text(ctx, b, F_SUB, PBL_IF_ROUND_ELSE(h - 48, h - NOTE_H - 4), NOTE_H, 0, w, GTextAlignmentCenter, log_pending() ? T.dim : T.ok);
}

static void draw_pause(GContext *ctx, int w, int h) {
  int up = PBL_IF_ROUND_ELSE(h / 2 - h * 11 / 40, h / 6), down = h - up;
  int edge = PBL_IF_ROUND_ELSE(24, 0), half = PBL_IF_BW_ELSE(13, 17);
  text(ctx, "Passer", F_LISTB, up - half, 30, 0, w - 8 - edge, GTextAlignmentRight, T.fg);
  text(ctx, "Reprendre", F_HR, h / 2 - half - PBL_IF_BW_ELSE(0, 3), 34, 0, w - 8, GTextAlignmentRight, T.ok);
  text(ctx, "Terminer", F_LISTB, down - half, 30, 0, w - 8 - edge, GTextAlignmentRight, T.bad);
  text(ctx, "En pause", F_SUB, h / 2 - PBL_IF_ROUND_ELSE(11, PBL_IF_BW_ELSE(34, 56)), 22, PBL_IF_ROUND_ELSE(14, 6), w / 2, GTextAlignmentLeft, T.dim);
  draw_hr(ctx, PBL_IF_BW_ELSE(6, 8), h - PBL_IF_BW_ELSE(60, 78));
}

static void draw(Layer *l, GContext *ctx) {
  GRect b = layer_get_bounds(l);
  int w = b.size.w - BAR_W, h = b.size.h;
  graphics_context_set_fill_color(ctx, T.bg);
  graphics_fill_rect(ctx, b, 0, GCornerNone);
  Icon up = IC_NONE, sel = IC_NONE, down = IC_NONE;
  if (s_paused) {
    draw_pause(ctx, w, h);
    up = IC_SKIP; sel = IC_PLAY; down = IC_STOP;
  } else if (s_phase == PH_WORK) {
    draw_work(ctx, w, h);
    sel = IC_CHECK;
    if (can_undo()) up = IC_UNDO;
  } else if (s_phase == PH_REST && s_entry) {
    draw_entry(ctx, w, h);
    up = IC_PLUS; sel = IC_CHECK; down = IC_MINUS;
  } else if (s_phase == PH_REST) {
    draw_next(ctx, w, h);
    sel = IC_PLAY;
    if (s_editable) up = IC_UNDO;
  } else {
    draw_summary(ctx, w, h);
    sel = IC_CHECK;
  }
  if (!s_paused && s_phase != PH_SUMMARY) theme_draw_icon(ctx, GPoint(PAUSE_X, PAUSE_Y), IC_PAUSE, T.dim);  // bouton de gauche
  theme_draw_bar(ctx, b, up, sel, down);
}

// ---------------------------------------------------------------- boutons

static void on_select(ClickRecognizerRef r, void *ctx) {
  if (s_phase == PH_SUMMARY) window_stack_pop(true);
  else if (s_paused) set_paused(false);
  else if (s_phase == PH_WORK) { vibe_short(); finish_set(false); }
  else if (s_final) enter_summary(0);
  else if (s_entry) { s_entry = false; s_auto_shown = true; }  // le chrono de repos continue
  else enter_work();
  layer_mark_dirty(s_layer);
}

static void on_up(ClickRecognizerRef r, void *ctx) {
  if (s_paused) {
    if (click_number_of_clicks_counted(r) > 1) return;
    set_paused(false);
    skip();
  } else if (can_undo()) {
    if (click_number_of_clicks_counted(r) > 1) return;
    undo_start();
  } else if (s_phase == PH_REST && s_entry) {
    if (s_done < 999) s_done++;
  } else if (s_phase == PH_REST && s_editable && click_number_of_clicks_counted(r) <= 1) {
    s_entry = true;  // revient corriger la saisie
  }
  layer_mark_dirty(s_layer);
}

static void on_down(ClickRecognizerRef r, void *ctx) {
  if (s_paused) {
    if (click_number_of_clicks_counted(r) > 1) return;
    set_paused(false);
    if (s_phase == PH_WORK) {
      finish_set(false);
      if (s_editable) {  // laisse corriger le nombre de répétitions avant le bilan
        s_final = true;
        enter_rest(NO_COUNTDOWN);
      }
    }
    if (s_phase != PH_SUMMARY && !(s_final && s_editable)) enter_summary(1);
  } else if (s_phase == PH_REST && s_entry && s_done > 0) {
    s_done--;
  }
  layer_mark_dirty(s_layer);
}

static void on_back(ClickRecognizerRef r, void *ctx) {
  if (s_phase == PH_SUMMARY) window_stack_pop(true);
  else set_paused(!s_paused);
  layer_mark_dirty(s_layer);
}

static void clicks(void *ctx) {
  window_single_click_subscribe(BUTTON_ID_SELECT, on_select);
  window_single_click_subscribe(BUTTON_ID_BACK, on_back);
  window_single_repeating_click_subscribe(BUTTON_ID_UP, 120, on_up);
  window_single_repeating_click_subscribe(BUTTON_ID_DOWN, 120, on_down);
}

// ---------------------------------------------------------------- fenêtre

static void load(Window *w) {
  Layer *root = window_get_root_layer(w);
  s_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_layer, draw);
  layer_add_child(root, s_layer);

  time_ms(&s_t0_s, &s_t0_ms);
  s_wall = 0;
  s_paused = s_final = s_editable = false;
  s_pause_total = 0;
  s_last_sec = (uint32_t)-1;
  s_last_reps = 0;
  s_last_ex = 0;
  s_entry = s_auto_shown = false;
  s_hr = s_hr_max = 0;
  s_hr_alert_at = s_hr_sum = s_hr_n = 0;
  s_tot_dist = s_tot_reps = s_tot_ms = 0;
  s_tot_sets = 0;

  log_open((uint32_t)s_t0_s);
  rec(LOG_START); r8(1); r32((uint32_t)s_t0_s); rstr(s_prg.name); rec_end();
  health_service_events_subscribe(health_cb, NULL);
  health_service_set_heart_rate_sample_period(1);
  program_first(&s_prg, &s_cur);
  enter_rest(g_settings.prep_s ? g_settings.prep_s * 1000 : 1000);
  s_timer = app_timer_register(FRAME_MS, frame, NULL);
}

static void unload(Window *w) {
  if (s_phase != PH_SUMMARY) enter_summary(1);  // l'app se ferme en pleine séance
  if (s_timer) app_timer_cancel(s_timer);
  s_timer = NULL;
  health_service_events_unsubscribe();
  layer_destroy(s_layer);
  window_destroy(w);
  s_window = NULL;
}

void session_push(uint8_t index) {
  if (s_window || !store_program_load(index, &s_prg)) return;
  s_window = window_create();
  window_set_background_color(s_window, T.bg);
  window_set_click_config_provider(s_window, clicks);
  window_set_window_handlers(s_window, (WindowHandlers){.load = load, .unload = unload});
  window_stack_push(s_window, true);
}
