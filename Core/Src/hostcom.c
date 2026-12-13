/*
 * hostcom.c
 *
 *  Created on: 6 déc. 2026
 *      Author: phil
 */

#include <hostcom.h>
#include "usbd_cdc_if.h"

void usbMessagesHandler(uint8_t* Buf, uint32_t *Len) {

	  if (*Len > 0)
	  {
	    char cmd = (char)Buf[0]; // On lit le premier caractère reçu
	    static char reply[64] = {0};

	    switch (cmd)
	    {
	      case '1':
	        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_6); // Inverse LED D2
	        strcpy(reply, "LED D2 (PA6) basculee\r\n");
	        break;

	      case '2':
	        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_7); // Inverse LED D3
	        strcpy(reply, "LED D3 (PA7) basculee\r\n");
	        break;

	      case '0':
	        /* Rappel : sur la F4VE, GPIO_PIN_SET éteint les LED D2 et D3 */
	        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6 | GPIO_PIN_7, GPIO_PIN_SET);
	        strcpy(reply, "Toutes les LED eteintes\r\n");
	        break;

	      case '?':
	        strcpy(reply, "Commandes : [1] LED D2 | [2] LED D3 | [0] Eteindre\r\n");
	        break;

	      default:
	        /* Ignore les retours chariot (\r ou \n) */
	        if (cmd != '\r' && cmd != '\n')
	        {
	          strcpy(reply, "Commande inconnue (tapez ? pour l'aide)\r\n");
	        }
	        break;
	    }

	    /* Envoie la réponse au PC si un message a été préparé */
	    if (reply[0] != '\0')
	    {
	      CDC_Transmit_FS((uint8_t*)reply, strlen(reply));
	    }
	  }




}


