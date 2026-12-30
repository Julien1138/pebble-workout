#pragma once
// Journal de séance : flux d'octets découpé en blocs, gardé dans la mémoire de la montre jusqu'à
// ce que le téléphone confirme l'avoir reçu. Une séance sans téléphone n'est donc pas perdue.
//
// Bloc : u32 séance (heure de début) | u16 rang | u8 flags (bit0 : dernier) | u8 len | données
#include <pebble.h>

enum { LOG_START = 1, LOG_SET, LOG_ACC, LOG_SETEND, LOG_LABEL, LOG_HR, LOG_RUN, LOG_END, LOG_CANCEL };

void log_init(void);                 // ferme une séance interrompue
void log_open(uint32_t session);
void log_write(const void *data, uint16_t len);
bool log_has_room_for_acc(void);
void log_service(void);              // écrit au plus un bloc ; à appeler chaque seconde
void log_close(void);
uint16_t log_pending(void);          // blocs à envoyer

// Lecture par comm.c : copie des blocs entiers, rend le numéro du dernier bloc copié.
uint16_t log_peek(uint8_t *out, uint16_t max, uint32_t *last_seq);
void log_ack(uint32_t seq);
