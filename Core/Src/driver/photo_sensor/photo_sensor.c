/*
 * photo_sensor.c
 *
 *  Created on: 2026. 11. 5.
 *      Author: kccistc
 */

#include "photo_sensor.h"

static const photo_sensor_t sensors[PHOTO_SENSOR_COUNT] = {
	{GPIOC, GPIO_PIN_12},
	{GPIOC, GPIO_PIN_11},
	{GPIOC, GPIO_PIN_10},
};

static volatile uint8_t  event_flags = 0;			
static volatile uint32_t last_tick[PHOTO_SENSOR_COUNT];

void photo_sensor_init(void)
{
	event_flags = 0;
	for (int i = 0; i < PHOTO_SENSOR_COUNT; i++) {
		last_tick[i] = 0;
	}
}

bool photo_sensor_is_blocked(int idx)
{
	if (idx < 0 || idx >= PHOTO_SENSOR_COUNT) return false;
	return HAL_GPIO_ReadPin(sensors[idx].GPIOx, sensors[idx].GPIO_Pin) == GPIO_PIN_SET;
}

int photo_sensor_get_event(void)
{
	for (int i = 0; i < PHOTO_SENSOR_COUNT; i++) {
		uint8_t mask = (1U << i);
		if (event_flags & mask) {
			__disable_irq();
			event_flags &= ~mask;
			__enable_irq();
			return i;
		}
	}
	return PHOTO_SENSOR_NONE;
}

void photo_sensor_ISR(uint16_t GPIO_Pin)
{
	uint32_t now = HAL_GetTick();

	for (int i = 0; i < PHOTO_SENSOR_COUNT; i++) {
		if (GPIO_Pin == sensors[i].GPIO_Pin) {
			if (now - last_tick[i] >= PHOTO_DEBOUNCE_MS) {
				last_tick[i] = now;
				event_flags |= (1U << i);
			}
			break;
		}
	}
}
