/*
 * hostcom.c
 *
 *  Created on: 6 déc. 2026
 *      Author: phil
 */

#include <hostcom.h>
#include "sump.h"
#include "usbd_cdc_if.h"

void usbMessagesHandler(uint8_t* Buf, uint32_t *Len) {

	  if (*Len > 0)
	  {
		  SUMP_ProcessBytes(Buf, *Len);
	  }
}


