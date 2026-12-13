/*
 * menumanager.c
 *
 *  Created on: 6 déc. 2026
 *      Author: phil
 */


#include <stdbool.h>
#include <stdio.h>
#include "main.h"
#include "menuengine.h"
#include <stddef.h>
#include "usbd_cdc_if.h"

#include "ssd1306.h"
#include "ssd1306_fonts.h"

void endMenu(void);

 void setFreq10m(void);
 void setFreq1m(void);
 void showInfo(void);
 void start_sump(void);
 void toggleChannels(void);
 void back(void);

const MenuItem MainMenu_sub_1[] = {
    {"1 MHz", NULL, 0, setFreq1m},
    {"10 MHz", NULL, 0, setFreq10m},
    {"Retour", NULL, 0, Menu_BackAction},
};

const MenuItem MainMenu[] = {
    {"Mode SUMP", NULL, 0, start_sump},
    {"Frequence", MainMenu_sub_1, 3, NULL},
    {"Canaux : 32", NULL, 0, toggleChannels},
    {"Info Carte", NULL, 0, showInfo},
    {"Retour", NULL, 0, endMenu},
};


volatile bool stayInMenu=false;
extern volatile bool g_btn_clicked;
extern I2C_HandleTypeDef hi2c3;

extern TIM_HandleTypeDef htim3;


void menuDo(void) {


	MenuContext menu;
	stayInMenu=true;
	Menu_Init(&menu, MainMenu, 5);
	Menu_RenderOLED(&menu);

	static char msg[64] = "Entering menuDo !\r\n";

	CDC_Transmit_FS((uint8_t*)msg, strlen(msg));

	int16_t oldCran=(int16_t)__HAL_TIM_GET_COUNTER(&htim3)/2;

	while (stayInMenu) {
		int16_t compteur = (int16_t)__HAL_TIM_GET_COUNTER(&htim3);
		int16_t cran = compteur/2; // Diviser par 4 (ou 2 selon le modèle d'encodeur) pour avoir +1 / -1 par cran

		if (cran!=oldCran) {
			Menu_Move(&menu, cran-oldCran);
			Menu_RenderOLED(&menu);
			oldCran=cran;

			snprintf(msg,sizeof(msg),"Cran : %d\r\n",cran);
			CDC_Transmit_FS((uint8_t*)msg, strlen(msg));
		}
		if (g_btn_clicked) {
			g_btn_clicked=false;

			Menu_Select(&menu);

			Menu_RenderOLED(&menu);
		}
		HAL_Delay(10);
	}
	strcpy(msg,"Leaving menuDo \r\n");
	CDC_Transmit_FS((uint8_t*)msg, strlen(msg));

	ssd1306_Fill(Black);
	ssd1306_SetCursor(10, 10);

	ssd1306_WriteString("Hello",Font_7x10, White);
	ssd1306_UpdateScreen();


}

void endMenu(void) {
	static char msg[64] = "Entering endMenu !\r\n";
	CDC_Transmit_FS((uint8_t*)msg, strlen(msg));

	stayInMenu=false;
}

void setFreq10m(void){}
 void setFreq1m(void){}
 void showInfo(void){}
 void start_sump(void){}
 void toggleChannels(void){}
 void back(void){}

