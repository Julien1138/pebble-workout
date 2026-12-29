#pragma once
#include <pebble.h>
void comm_init(void (*programs_changed)(void));
void comm_kick(void);  // relance l'envoi du journal s'il est arrêté
