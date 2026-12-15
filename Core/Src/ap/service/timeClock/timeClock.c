/*
 * timeClock.c
 *
 *  Created on: 2026. 11. 2.
 *      Author: kccistc
 *
 */

#include "timeClock.h"

#define TIMECLOCK_PERIOD_MS		1000

extern I2C_HandleTypeDef hi2c1;

static ds3231_datetime_t rtc_datetime;

void timeClock_init(void)
{
	ds3231_init(&hi2c1);
	ds3231_getDateTime(&rtc_datetime);
}

void timeClock_task(void)
{
	static uint32_t prevTime = 0;

	if (HAL_GetTick() - prevTime < TIMECLOCK_PERIOD_MS) {
		return;
	}
	prevTime = HAL_GetTick();

	ds3231_getDateTime(&rtc_datetime);
}

void timeClock_getDateTime(ds3231_datetime_t *dt)
{
	*dt = rtc_datetime;
}
