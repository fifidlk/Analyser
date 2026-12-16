#ifndef SUMP_H
#define SUMP_H

#include <stdint.h>
#include <stdbool.h>

/* Taille du buffer d'acquisition : 16 384 échantillons de 32 bits = 64 Ko de RAM */
#define SUMP_MAX_SAMPLES 16384

/* Drapeau levé quand PulseView envoie '0x01' (Run) : traité dans main.c */
extern volatile bool g_sump_run_requested;

void SUMP_ProcessBytes(const uint8_t *buf, uint32_t len);
void SUMP_Task(void); // À appeler dans la boucle while(1) de main.c
//static void SUMP_SendUSBBlocking(const uint8_t *data, uint16_t len);

#endif
