#pragma once
// Journal de séance : suite de messages Event (proto/workout.proto) découpée en blocs, gardée dans
// la mémoire de la montre jusqu'à ce que le téléphone confirme l'avoir reçue.
// Une séance sans téléphone n'est donc pas perdue.
#include <pebble.h>
#include "proto/workout.pb.h"

void log_init(void);                 // ferme une séance interrompue
void log_open(uint32_t session);
void log_event(const workout_Event *e);
bool log_has_room_for_sensors(void);
void log_service(void);              // écrit au plus un bloc ; à appeler chaque seconde
void log_close(void);
bool log_is_open(void);
uint32_t log_session(void);
uint16_t log_pending(void);          // blocs à envoyer

// Copie des blocs entiers, prêts à l'envoi (champ « chunks » de ToPhone), et le numéro du dernier.
uint16_t log_peek(uint8_t *out, uint16_t max, uint32_t *last_seq);
void log_ack(uint32_t seq);
