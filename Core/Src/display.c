/*
 * display.c
 *
 *  Created on: 6 déc. 2026
 *      Author: phil
 */


#include "ssd1306.h"
#include "display.h"
#include "ssd1306_fonts.h"
#include "usb_device.h"


// initialisation de l'ecran oled

bool initDisplay(void) {
	HAL_I2C_DeInit(&hi2c3);
	HAL_Delay(10);
	HAL_I2C_Init(&hi2c3);
	HAL_Delay(50);
	ssd1306_Init();
	HAL_Delay(200);
	ssd1306_Fill(Black);
	ssd1306_SetCursor(10, 10);

	ssd1306_WriteString("Hello",Font_7x10, White);
	ssd1306_UpdateScreen();
	return 1;
}

void displayMessage(char* msg) {
	ssd1306_Fill(Black);
	ssd1306_SetCursor(10, 10);
	ssd1306_WriteString(msg,Font_7x10, White);
	ssd1306_UpdateScreen();

}
