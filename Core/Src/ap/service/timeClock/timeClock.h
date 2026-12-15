/*
 * timeClock.h
 *
 *  Created on: 2026. 11. 2.
 *      Author: kccistc
 *
 */

#ifndef SRC_AP_SERVICE_TIMECLOCK_TIMECLOCK_H_
#define SRC_AP_SERVICE_TIMECLOCK_TIMECLOCK_H_

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include "../../../driver/DS3231/DS3231.h"

/* ---------------- API ---------------- */
void timeClock_init(void);                              
void timeClock_task(void);                              
void timeClock_getDateTime(ds3231_datetime_t *dt);      

#endif /* SRC_AP_SERVICE_TIMECLOCK_TIMECLOCK_H_ */
