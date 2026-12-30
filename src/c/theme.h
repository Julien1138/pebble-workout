#pragma once
#include <pebble.h>

typedef struct {
  GColor bg, fg, dim, faint, accent, ok, bad, cool, band, bar, bar_icon, select;
} Theme;

extern Theme T;
void theme_apply(bool day);

// Bande de droite : une icône en face de chaque bouton (haut, milieu, bas).
// Sur écran rond, la bande suit le bord : sa largeur reste la même à toutes les hauteurs.
#if defined(PBL_PLATFORM_DIORITE) || defined(PBL_PLATFORM_FLINT)
#define BAR_W 15
#else
#define BAR_W 20
#endif
typedef enum { IC_NONE, IC_CHECK, IC_PLAY, IC_PLUS, IC_MINUS, IC_UNDO, IC_SKIP, IC_STOP, IC_UP, IC_DOWN, IC_PAUSE, IC_CLOSE } Icon;
void theme_draw_bar(GContext *ctx, GRect bounds, Icon up, Icon select, Icon down);
void theme_draw_icon(GContext *ctx, GPoint c, Icon icon, GColor color);
