#include "sump.h"
#include "display.h"
#include "usbd_cdc_if.h"
#include "usb_device.h"
#include "main.h"
#include <string.h>

extern TIM_HandleTypeDef htim2;

/* 16 384 échantillons de 32 bits = 64 Ko de RAM */
static uint32_t captureBuffer[SUMP_MAX_SAMPLES];

static uint32_t sumpDivider = 0;
static uint32_t sumpReadCount = 1024;
static uint8_t  sumpFlags = 0; // Bit 0..3 : 1 = groupe de 8 canaux désactivé

volatile bool itFlagCaptureRequested = false;
volatile bool itFlagSumpMetadataRequested =false;
volatile bool itFlagAbortCapture =false;




extern USBD_HandleTypeDef hUsbDeviceFS;

static void SUMP_SendUSB(const uint8_t *data, uint16_t len)
{
    uint32_t timeout = HAL_GetTick() + 1000;
    while (CDC_Transmit_FS((uint8_t*)data, len) == USBD_BUSY)
    {
        if (HAL_GetTick() > timeout) break;
    }
}

static void SUMP_SendMetadata(void)
{
    static uint8_t meta[64];
    uint8_t idx = 0;

    /* 0x01 : Nom de l'appareil (chaîne terminée par \0) */
    meta[idx++] = 0x01;
    const char *name = "STM32F4VE-68xx";
    memcpy(&meta[idx], name, strlen(name) + 1);
    idx += strlen(name) + 1;

    /* 0x02 : Version firmware (chaîne terminée par \0) */
    meta[idx++] = 0x02;
    const char *ver = "1.0";
    memcpy(&meta[idx], ver, strlen(ver) + 1);
    idx += strlen(ver) + 1;

    /* 0x21 : Taille mémoire en octets (uint32 big-endian -> 65536) */
    uint32_t mem_bytes = SUMP_MAX_SAMPLES * 4;
    meta[idx++] = 0x21;
    meta[idx++] = (mem_bytes >> 24) & 0xFF;
    meta[idx++] = (mem_bytes >> 16) & 0xFF;
    meta[idx++] = (mem_bytes >> 8)  & 0xFF;
    meta[idx++] = mem_bytes & 0xFF;

    /* 0x23 : Fréquence max en Hz (uint32 big-endian -> 8 000 000 = 0x007A1200) */
    uint32_t max_rate = 8000000;
    meta[idx++] = 0x23;
    meta[idx++] = (max_rate >> 24) & 0xFF;
    meta[idx++] = (max_rate >> 16) & 0xFF;
    meta[idx++] = (max_rate >> 8)  & 0xFF;
    meta[idx++] = max_rate & 0xFF;

    /* 0x40 : Nombre de sondes (uint8 court -> 32 = 0x20) */
    meta[idx++] = 0x40;
    meta[idx++] = 32;

    /* 0x41 : Version protocole SUMP (uint8 court -> 2 = 0x02) */
    meta[idx++] = 0x41;
    meta[idx++] = 0x02;

    /* 0x00 : Fin des métadonnées */
    meta[idx++] = 0x00;

    uint32_t t0 = HAL_GetTick();
    while (CDC_Transmit_FS(meta, idx) == USBD_BUSY)
    {
        if ((HAL_GetTick() - t0) > 500) break;
    }
}

void SUMP_ProcessBytes(const uint8_t *buf, uint32_t len)
{
	for (uint32_t i = 0; i < len; i++)
	{
		uint8_t command = buf[i];
		uint32_t arg=0;


		if ((command & 0x80) == 0) // commande courte lire un octet et exec la commande
		{
			switch (command)
			{
			case 0x00: 	; // TODO effectuer vraiment le reset
			break;
			case 0x01: itFlagCaptureRequested = true; break;
			case 0x02: CDC_Transmit_FS((uint8_t*)"1ALS", 4); break;
			case 0x04: itFlagSumpMetadataRequested = true;  break;
			case 0x05: itFlagAbortCapture=true;break;
			default: break;
			}
		}

		else				// commande longue, lire 4 octets de plus.
		{
			arg=0;
			arg = (uint32_t)buf[++i];
			arg |= ((uint32_t)buf[++i] << 8);
			arg |=  ((uint32_t)buf[++i] << 16);
			arg |=  ((uint32_t)buf[++i] << 24);

			switch (command)
			{
			case 0x80: // Set Divider (base SUMP = 100 MHz -> Fech = 100 MHz / (divider + 1))
				sumpDivider = arg & 0x00FFFFFF;
				break;

			case 0x81: // Set Read Count
				sumpReadCount = ((arg & 0xFFFF) + 1) * 4;
				if (sumpReadCount > SUMP_MAX_SAMPLES)
					sumpReadCount = SUMP_MAX_SAMPLES;
				break;

			case 0x82: // Set Flags (bits 2..5 = groupes de 8 canaux désactivés)
				sumpFlags = (arg >> 2) & 0x0F;
				break;

			default:
				break;
			}
		}
	}
}

void SUMP_Task(void)
{
//    if (!g_sump_run_requested) return;

	if (itFlagSumpMetadataRequested) {
		itFlagSumpMetadataRequested=false;
		SUMP_SendMetadata();
	}

	if (itFlagCaptureRequested){
    itFlagCaptureRequested = false;

    /* Allume LED D2 (PA6) */
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);

    /* Calcul de la période TIM2 (horloge TIM2 = 80 MHz si HCLK=160 MHz, ou 84 MHz si HCLK=168 MHz)
     * En SUMP : Fech = 100 MHz / (sump_divider + 1)
     * Donc Period_TIM2 = (80 MHz / Fech) - 1 = ((sump_divider + 1) * 4 / 5) - 1
     * Exemples :
     *   - PulseView 8 MHz (divider = 11.5 -> 12) -> Period = 9  (8.00 MHz)
     *   - PulseView 4 MHz (divider = 24)        -> Period = 19 (4.00 MHz)
     *   - PulseView 2 MHz (divider = 49)        -> Period = 39 (2.00 MHz)
     *   - PulseView 1 MHz (divider = 99)        -> Period = 79 (1.00 MHz) */
    uint32_t period = (((sumpDivider + 1) * 4) / 5);
    if (period < 10) period = 10; // Plafonne à 8 MHz max (Period = 9) pour garantir le temps de boucle
    TIM2->PSC = 0;
    TIM2->ARR = period - 1;
    TIM2->CNT = 0;
    TIM2->SR  = 0;
    TIM2->CR1 |= TIM_CR1_CEN; // Démarre TIM2

    /* 1. ACQUISITION CADENCÉE PAR TIM2 */
    __disable_irq();
    for (uint32_t i = 0; i < sumpReadCount; i++)
    {
        /* Attend le front d'horloge matériel de TIM2 */
        while ((TIM2->SR & TIM_SR_UIF) == 0) { }
        TIM2->SR = 0;

        /* Toggle PC0 à chaque échantillon (fréquence PC0 = Fech / 2) */
        GPIOC->ODR ^= GPIO_PIN_0;

        /* Lecture 32 bits simultanée : GPIOD (A0..A15) + GPIOB (D0..D7 + signaux contrôle) */
        captureBuffer[i] = (uint32_t)(GPIOD->IDR) | ((uint32_t)(GPIOB->IDR) << 16);
    }
    __enable_irq();

    TIM2->CR1 &= ~TIM_CR1_CEN; // Arrête TIM2

    /* Éteint LED D2 */
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_SET);

    /* 2. ENVOI VERS PULSEVIEW PAR PAQUETS DE 64 OCTETS (taille native USB FS) */
    static uint8_t tx_chunk[64];
    uint8_t tx_idx = 0;

    for (int32_t i = (int32_t)sumpReadCount - 1; i >= 0; i--)
    {
        uint32_t sample = captureBuffer[i];

        if ((sumpFlags & 0x01) == 0) tx_chunk[tx_idx++] = (sample >> 0)  & 0xFF;
        if ((sumpFlags & 0x02) == 0) tx_chunk[tx_idx++] = (sample >> 8)  & 0xFF;
        if ((sumpFlags & 0x04) == 0) tx_chunk[tx_idx++] = (sample >> 16) & 0xFF;
        if ((sumpFlags & 0x08) == 0) tx_chunk[tx_idx++] = (sample >> 24) & 0xFF;

        if (tx_idx >= 60)
        {
            SUMP_SendUSB(tx_chunk, tx_idx);
            tx_idx = 0;
        }
    }

    if (tx_idx > 0)
    {
    	SUMP_SendUSB(tx_chunk, tx_idx);
    }
	}
}
