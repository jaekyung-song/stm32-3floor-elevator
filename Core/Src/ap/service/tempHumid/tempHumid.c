/*
 * tempHumid.c
 *
 *  Created on: 2026. 11. 5.
 *      Author: kccistc
 */

#include "tempHumid.h"
#include "../../../driver/DHT11/DHT11.h"

#define dht_port			GPIOC
#define dht_pin				GPIO_PIN_8

#define TEMPHUMID_PERIOD_MS	2000	

static dht11_data_t tempHumid_data;
static bool tempHumid_valid = false;		

void tempHumid_init(void)
{
	dht11_init(dht_port, dht_pin);
}

bool tempHumid_get(uint8_t *t_int, uint8_t *t_dec, uint8_t *h_int)
{
	if (!tempHumid_valid) return false;

	*t_int = tempHumid_data.t_int;
	*t_dec = tempHumid_data.t_dec;
	*h_int = tempHumid_data.h_int;
	return true;
}

void tempHumid_task(void)
{
	static uint32_t prevTime = 0;

	if (HAL_GetTick() - prevTime < TEMPHUMID_PERIOD_MS) {
		return;
	}
	prevTime = HAL_GetTick();

	if (dht11_read(&tempHumid_data) != DHT11_OK) {
		return;		
	}
	tempHumid_valid = true;
}
