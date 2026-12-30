#pragma once
#include <pebble.h>
#include "proto/workout.pb.h"

void comm_init(void (*programs_changed)(void));
void comm_service(void);   // à appeler chaque seconde
void comm_kick(void);      // envoie tout de suite ce qui attend

// Le JavaScript du téléphone répond : la trace et les capteurs peuvent être enregistrés.
bool comm_phone_ok(void);

// État voulu pour le GPS du téléphone, renvoyé jusqu'à ce que celui-ci l'applique.
void comm_gps(uint32_t session, uint32_t run, workout_GpsMode mode);
void comm_gps_cancel(uint32_t run);
// Distance de la course « run » si le GPS la suit en ce moment.
bool comm_gps_distance(uint32_t run, uint32_t *meters);
