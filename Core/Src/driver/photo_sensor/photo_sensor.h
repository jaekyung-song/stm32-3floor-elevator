/*
 * photo_sensor.h
 *
 *  Created on: 2026. 11. 5.
 *      Author: kccistc
 *
 */

#ifndef SRC_DRIVER_PHOTO_SENSOR_PHOTO_SENSOR_H_
#define SRC_DRIVER_PHOTO_SENSOR_PHOTO_SENSOR_H_

#include "stm32f4xx_hal.h"
#include <stdbool.h>

#define PHOTO_SENSOR_COUNT		3
#define PHOTO_SENSOR_NONE		(-1)
#define PHOTO_DEBOUNCE_MS		50		

typedef struct {
	GPIO_TypeDef* GPIOx;
	uint16_t GPIO_Pin;
} photo_sensor_t;

void photo_sensor_init(void);
bool photo_sensor_is_blocked(int idx);		
void photo_sensor_ISR(uint16_t GPIO_Pin);	
int  photo_sensor_get_event(void);			

#endif /* SRC_DRIVER_PHOTO_SENSOR_PHOTO_SENSOR_H_ */
