/*
 * ap_main.c
 *
 *  Created on: 2026. 11. 5.
 *      Author: kccistc
 *
 */

#include "ap_main.h"
#include "../driver/photo_sensor/photo_sensor.h"
#include "service/elevator/elevator.h"
#include "service/ruler/ruler.h"
#include "service/tempHumid/tempHumid.h"
#include "service/sound/sound.h"
#include "service/timeClock/timeClock.h"
#include "service/display/display.h"
#include "service/remote/remote.h"

#define ELEV_UP_DIST_DIR	RULER_DIR_INC		

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	switch (GPIO_Pin) {
	case GPIO_PIN_6:						// PC6 : HC-SR04 Echo
		ruler_ISR();
		break;
	case GPIO_PIN_10:					
	case GPIO_PIN_11:
	case GPIO_PIN_12:
		photo_sensor_ISR(GPIO_Pin);
		break;
	default:
		break;
	}
}

static void ap_syncRulerDir(void)
{
	static elev_dir_t prev = ELEV_DIR_STOP;
	elev_dir_t d = elevator_getDir();

	if (d == prev) return;
	prev = d;

	if (d == ELEV_DIR_UP) {
		ruler_setDirection(ELEV_UP_DIST_DIR);
	}
	else if (d == ELEV_DIR_DOWN) {
		ruler_setDirection((ELEV_UP_DIST_DIR == RULER_DIR_INC) ? RULER_DIR_DEC : RULER_DIR_INC);
	}
	else {
		ruler_setDirection(RULER_DIR_FREE);
	}
}

static void ap_init(void)
{
	display_init();					
	timeClock_init();
	tempHumid_init();
	ruler_init();
	elevator_init();
	sound_init();
	remote_init();					
}

int ap_main(void)
{
	ap_init();

	while (1)
	{
		elevator_task();		
		sound_task();

		ap_syncRulerDir();
		tempHumid_task();		
		ruler_task();			
		timeClock_task();		
		display_task();			
		remote_task();			
	}

	return 0;
}
