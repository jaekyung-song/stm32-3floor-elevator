
/*
 * sound.c
 *
 *  Created on: 2026. 10. 30.
 *      Author: kccistc
 */

#include "sound.h"
#include "../../../driver/buzzer/buzzer.h"

#define C6   1047
#define CS6  1109
#define D6   1175
#define DS6  1245
#define E6   1319
#define F6   1397
#define FS6  1480
#define G6   1568
#define GS6  1661
#define A6   1760
#define AS6  1865
#define B6   1976

#define C5   (C6 / 2)
#define D5   (D6 / 2)
#define E5   (E6 / 2)
#define F5   (F6 / 2)
#define G5   (G6 / 2)
#define A5   (A6 / 2)
#define B5   (B6 / 2)

#define C7   (C6 * 2)
#define D7   (D6 * 2)
#define E7   (E6 * 2)
#define F7   (F6 * 2)
#define G7   (G6 * 2)
#define A7   (A6 * 2)
#define B7   (B6 * 2)

#define ELEVATOR_BUTTON_SOUND_MS   200

#define ELEVATOR_ARRIVAL_HIGH_MS   150
#define ELEVATOR_ARRIVAL_GAP_MS     40
#define ELEVATOR_ARRIVAL_LOW_MS    350

extern TIM_HandleTypeDef htim1;

typedef enum
{
	SOUND_ELEVATOR_IDLE = 0,
	SOUND_ELEVATOR_BUTTON,
	SOUND_ELEVATOR_ARRIVAL_HIGH,
	SOUND_ELEVATOR_ARRIVAL_GAP,
	SOUND_ELEVATOR_ARRIVAL_LOW

} sound_elevator_state_t;

static sound_elevator_state_t elevator_sound_state =
		SOUND_ELEVATOR_IDLE;

static uint32_t elevator_sound_tick = 0;

void sound_init(void)
{
	buzzer_init(&htim1, TIM_CHANNEL_4);

	elevator_sound_state = SOUND_ELEVATOR_IDLE;
	elevator_sound_tick = 0;
}

/* ---------------------------------------
 * G6 : 1568Hz, 200ms
 * --------------------------------------- */
 void sound_elevator_button(void)
 {
	 if (elevator_sound_state == SOUND_ELEVATOR_ARRIVAL_HIGH ||
			 elevator_sound_state == SOUND_ELEVATOR_ARRIVAL_GAP ||
			 elevator_sound_state == SOUND_ELEVATOR_ARRIVAL_LOW)
	 {
		 return;
	 }

	 buzzer_on(G6);

	 elevator_sound_tick = HAL_GetTick();
	 elevator_sound_state = SOUND_ELEVATOR_BUTTON;
 }

 void sound_elevator_arrival(void)
 {
	 buzzer_on(E6);

	 elevator_sound_tick = HAL_GetTick();
	 elevator_sound_state = SOUND_ELEVATOR_ARRIVAL_HIGH;
 }

 void sound_task(void)
 {
	 uint32_t now = HAL_GetTick();

	 switch (elevator_sound_state)
	 {
	 case SOUND_ELEVATOR_IDLE:
		 break;

	 case SOUND_ELEVATOR_BUTTON:

		 if (now - elevator_sound_tick >=
				 ELEVATOR_BUTTON_SOUND_MS)
		 {
			 buzzer_off();
			 elevator_sound_state = SOUND_ELEVATOR_IDLE;
		 }
		 break;

	 case SOUND_ELEVATOR_ARRIVAL_HIGH:

		 if (now - elevator_sound_tick >=
				 ELEVATOR_ARRIVAL_HIGH_MS)
		 {
			 buzzer_off();

			 elevator_sound_tick = now;
			 elevator_sound_state =
					 SOUND_ELEVATOR_ARRIVAL_GAP;
		 }
		 break;

	 case SOUND_ELEVATOR_ARRIVAL_GAP:

		 if (now - elevator_sound_tick >=
				 ELEVATOR_ARRIVAL_GAP_MS)
		 {
			 buzzer_on(C6);

			 elevator_sound_tick = now;
			 elevator_sound_state =
					 SOUND_ELEVATOR_ARRIVAL_LOW;
		 }
		 break;

	 case SOUND_ELEVATOR_ARRIVAL_LOW:

		 if (now - elevator_sound_tick >=
				 ELEVATOR_ARRIVAL_LOW_MS)
		 {
			 buzzer_off();
			 elevator_sound_state = SOUND_ELEVATOR_IDLE;
		 }
		 break;

	 default:
		 buzzer_off();
		 elevator_sound_state = SOUND_ELEVATOR_IDLE;
		 break;
	 }
 }
