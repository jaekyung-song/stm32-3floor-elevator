/*
 * tempHumid.h
 *
 *  Created on: 2026. 11. 5.
 *      Author: kccistc
 */

#ifndef SRC_AP_SERVICE_TEMPHUMID_TEMPHUMID_H_
#define SRC_AP_SERVICE_TEMPHUMID_TEMPHUMID_H_

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

/* ---------------- API ---------------- */
void tempHumid_init(void);    
bool tempHumid_get(uint8_t *t_int, uint8_t *t_dec, uint8_t *h_int);  
void tempHumid_task(void);    

#endif /* SRC_AP_SERVICE_TEMPHUMID_TEMPHUMID_H_ */
