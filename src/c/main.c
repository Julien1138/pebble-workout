#include <pebble.h>
#include "comm.h"
#include "log_store.h"
#include "session.h"
#include "store.h"
#include "theme.h"

static Window *s_window;
static MenuLayer *s_menu;
static Layer *s_bar;
static uint8_t s_count;
static char s_names[PRG_MAX][PRG_NAME];
static char s_info[PRG_MAX][24];
static Program s_tmp;

static void colors(void);

static void reload(void) {
  s_count = store_program_count();
  for (uint8_t i = 0; i < s_count; i++) {
    if (store_program_load(i, &s_tmp)) {
      strncpy(s_names[i], s_tmp.name, PRG_NAME - 1);
      uint16_t n = program_total_sets(&s_tmp);
      snprintf(s_info[i], sizeof s_info[i], "%d %s", n, n > 1 ? "séries" : "série");
    } else {
      strcpy(s_names[i], "Illisible");
      strcpy(s_info[i], "à renvoyer du téléphone");
    }
  }
  if (s_menu) {
    colors();
    menu_layer_reload_data(s_menu);
  }
}

static uint16_t num_rows(MenuLayer *m, uint16_t section, void *ctx) { return s_count ? s_count : 1; }
static int16_t row_height(MenuLayer *m, MenuIndex *i, void *ctx) { return s_count ? 54 : 150; }
static int16_t header_height(MenuLayer *m, uint16_t section, void *ctx) { return 24; }

static void draw_header(GContext *ctx, const Layer *cell, uint16_t section, void *c) {
  GRect b = layer_get_bounds(cell);
  char buf[40];
  uint16_t p = log_pending();
  if (p) snprintf(buf, sizeof buf, "%d à envoyer", p);
  else strcpy(buf, "Workout");
  graphics_context_set_text_color(ctx, T.accent);
  graphics_draw_text(ctx, buf, fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD), GRect(8, -2, b.size.w - 16, 22),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}

static void draw_row(GContext *ctx, const Layer *cell, MenuIndex *i, void *c) {
  GRect b = layer_get_bounds(cell);
  if (!s_count) {
    graphics_draw_text(ctx, "Aucun programme.\nOuvrez les réglages de Workout dans l'app Pebble du téléphone.",
                       fonts_get_system_font(FONT_KEY_GOTHIC_24), GRect(8, 0, b.size.w - 16, b.size.h),
                       GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);
    return;
  }
  graphics_draw_text(ctx, s_names[i->row], fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD), GRect(8, -2, b.size.w - 12, 28),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  graphics_draw_text(ctx, s_info[i->row], fonts_get_system_font(FONT_KEY_GOTHIC_18), GRect(8, 26, b.size.w - 12, 22),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}

static void select_click(MenuLayer *m, MenuIndex *i, void *ctx) {
  if (s_count) session_push(i->row);
}

static void draw_bar(Layer *l, GContext *ctx) {
  theme_draw_bar(ctx, layer_get_bounds(l), IC_UP, s_count ? IC_PLAY : IC_NONE, IC_DOWN);
}

static void colors(void) {
  theme_apply(g_settings.day);
  window_set_background_color(s_window, T.bg);
  menu_layer_set_normal_colors(s_menu, T.bg, T.fg);
  menu_layer_set_highlight_colors(s_menu, T.select, GColorWhite);
}

static void window_load(Window *w) {
  Layer *root = window_get_root_layer(w);
  GRect b = layer_get_bounds(root);
  s_menu = menu_layer_create(GRect(0, 0, b.size.w - BAR_W, b.size.h));
  menu_layer_set_callbacks(s_menu, NULL, (MenuLayerCallbacks){
      .get_num_rows = num_rows, .get_cell_height = row_height, .get_header_height = header_height,
      .draw_header = draw_header, .draw_row = draw_row, .select_click = select_click});
  colors();
  menu_layer_set_click_config_onto_window(s_menu, w);
  layer_add_child(root, menu_layer_get_layer(s_menu));
  s_bar = layer_create(b);
  layer_set_update_proc(s_bar, draw_bar);
  layer_add_child(root, s_bar);
}

static void window_unload(Window *w) {
  layer_destroy(s_bar);
  menu_layer_destroy(s_menu);
  s_menu = NULL;
}

static void tick(struct tm *t, TimeUnits u) {
  comm_kick();
  if (window_stack_get_top_window() == s_window) layer_mark_dirty(menu_layer_get_layer(s_menu));
}

int main(void) {
  settings_load();
  theme_apply(g_settings.day);
  log_init();
  comm_init(reload);
  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_window_handlers(s_window, (WindowHandlers){.load = window_load, .unload = window_unload});
  reload();
  window_stack_push(s_window, true);
  tick_timer_service_subscribe(SECOND_UNIT, tick);
  app_event_loop();
  window_destroy(s_window);
}
