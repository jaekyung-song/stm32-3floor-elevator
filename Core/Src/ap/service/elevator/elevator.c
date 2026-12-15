
/*
 * elevator.c
 *
 *  Created on: 2026. 11. 6.
 *      Author: kccistc
 *
 *
 *
 *
 */

#include "elevator.h"
#include "../../../driver/led/led.h"
#include "../../../driver/button/button.h"
#include "../../../driver/StepMotor/StepMotor.h"
#include "../../../driver/photo_sensor/photo_sensor.h"
#include "../sound/sound.h"
#include <stdbool.h>


#define ELEV_UP_MOTOR_DIR       STEP_MOTOR_DIR_CCW
#define ELEV_DOWN_MOTOR_DIR     ((ELEV_UP_MOTOR_DIR == STEP_MOTOR_DIR_CW) ? STEP_MOTOR_DIR_CCW : STEP_MOTOR_DIR_CW)

#define ELEV_STEP_INTERVAL_MS   1       
#define ELEV_BTN_PERIOD_MS      10      
#define ELEV_DOOR_MS            2000    
#define ELEV_MOVE_TIMEOUT_MS    30000   

#define ELEV_TOP_FLOOR          (ELEV_FLOOR_COUNT - 1)
#define ELEV_BOTTOM_FLOOR       0


static led_t floor_led[ELEV_FLOOR_COUNT];
static button_t floor_btn[ELEV_FLOOR_COUNT];

static stepMotor_pin_t motorPin = {
		.port = {GPIOA, GPIOA, GPIOA, GPIOB},
		.pin  = {GPIO_PIN_0, GPIO_PIN_1, GPIO_PIN_4, GPIO_PIN_0}
};

static stepMotor_t motor;


static elev_state_t state = ELEV_STATE_IDLE;
static int cur_floor = ELEV_FLOOR_NONE;        
static elev_dir_t travel = ELEV_DIR_STOP;      
static bool req[ELEV_FLOOR_COUNT];             

static uint32_t move_start_ms = 0;             
static uint32_t door_start_ms = 0;             


static void elevator_showFloor(int floor)
{
	for (int i = 0; i < ELEV_FLOOR_COUNT; i++) {
		if (i == floor) led_on(&floor_led[i]);
		else            led_off(&floor_led[i]);
	}
}

static void elevator_clearRequests(void)
{
	for (int i = 0; i < ELEV_FLOOR_COUNT; i++) req[i] = false;
}

static bool elevator_hasRequestAhead(elev_dir_t d)
{
	for (int i = 0; i < ELEV_FLOOR_COUNT; i++) {
		if (!req[i]) continue;
		if (d == ELEV_DIR_UP   && i > cur_floor) return true;
		if (d == ELEV_DIR_DOWN && i < cur_floor) return true;
	}
	return false;
}

static elev_dir_t elevator_dirToAnyRequest(void)
{
	for (int i = 0; i < ELEV_FLOOR_COUNT; i++) {
		if (!req[i]) continue;
		if (i > cur_floor) return ELEV_DIR_UP;
		if (i < cur_floor) return ELEV_DIR_DOWN;
	}
	return ELEV_DIR_STOP;
}

static void elevator_motorStop(void)
{
	StepMotor_release(&motor);     
}

static void elevator_stopAll(void)
{
	elevator_motorStop();
	elevator_clearRequests();
	travel = ELEV_DIR_STOP;
	state = ELEV_STATE_IDLE;
}

static void elevator_depart(void)
{
	while (photo_sensor_get_event() != PHOTO_SENSOR_NONE) ;

	state = ELEV_STATE_MOVING;
	move_start_ms = HAL_GetTick();
}

void elevator_init(void)
{
	led_init(&floor_led[0], GPIOB, GPIO_PIN_13);
	led_init(&floor_led[1], GPIOB, GPIO_PIN_14);
	led_init(&floor_led[2], GPIOB, GPIO_PIN_15);

	button_init(&floor_btn[0], GPIOC, GPIO_PIN_0);
	button_init(&floor_btn[1], GPIOC, GPIO_PIN_1);
	button_init(&floor_btn[2], GPIOC, GPIO_PIN_3);

	motor.pin = &motorPin;
	motor.stepCounter = 0;

	photo_sensor_init();
	elevator_stopAll();

	cur_floor = ELEV_FLOOR_NONE;

	for (int i = 0; i < ELEV_FLOOR_COUNT; i++) {
		if (photo_sensor_is_blocked(i)) {
			cur_floor = i;
			break;
		}
	}

	elevator_showFloor(cur_floor);

	if (cur_floor == ELEV_FLOOR_NONE) {
		travel = ELEV_DIR_DOWN;
		state = ELEV_STATE_HOMING;
		move_start_ms = HAL_GetTick();
	}
}

static bool elevator_accept(int floor)
{
	if (floor < 0 || floor >= ELEV_FLOOR_COUNT) return false;
	if (state == ELEV_STATE_HOMING) return false;          
	if (cur_floor == ELEV_FLOOR_NONE) return false;
	if (floor == cur_floor) return false;                  
	if (req[floor]) return false;                          

	if (travel == ELEV_DIR_UP   && floor < cur_floor) return false;
	if (travel == ELEV_DIR_DOWN && floor > cur_floor) return false;

	req[floor] = true;

	if (state == ELEV_STATE_IDLE) {
		travel = (floor > cur_floor) ? ELEV_DIR_UP : ELEV_DIR_DOWN;
		elevator_depart();
	}
	return true;
}

bool elevator_request(int floor)
{
	if (elevator_accept(floor)) {
		sound_elevator_button();       
		return true;
	}
	return false;
}

elev_state_t elevator_getState(void)
{
	return state;
}

uint8_t elevator_getRequestMask(void)
{
	uint8_t mask = 0;
	for (int i = 0; i < ELEV_FLOOR_COUNT; i++) {
		if (req[i]) mask |= (1U << i);
	}
	return mask;
}

int elevator_getFloor(void)
{
	return cur_floor;
}

elev_dir_t elevator_getDir(void)
{
	if (state == ELEV_STATE_MOVING || state == ELEV_STATE_HOMING) return travel;
	return ELEV_DIR_STOP;
}


static void elevator_buttonProcess(void)
{
	static uint32_t btnTick = 0;

	if (HAL_GetTick() - btnTick < ELEV_BTN_PERIOD_MS) return;

	btnTick = HAL_GetTick();

	for (int i = 0; i < ELEV_FLOOR_COUNT; i++) {
		if (button_getState(&floor_btn[i]) == ACT_PUSH) {
			elevator_request(i);
		}
	}
}


static void elevator_sensorProcess(void)
{
	int floor = photo_sensor_get_event();

	if (floor == PHOTO_SENSOR_NONE) return;

	cur_floor = floor;
	elevator_showFloor(cur_floor);

	if (state == ELEV_STATE_HOMING) {
		elevator_stopAll();            
		return;
	}

	if (state != ELEV_STATE_MOVING) return;

	move_start_ms = HAL_GetTick();     

	if (req[cur_floor]) {
		req[cur_floor] = false;
		elevator_motorStop();
		sound_elevator_arrival();

		state = ELEV_STATE_DOOR;
		door_start_ms = HAL_GetTick();

		if (!elevator_hasRequestAhead(travel)) {
			travel = ELEV_DIR_STOP;
		}
		return;
	}

	if ((travel == ELEV_DIR_UP   && cur_floor >= ELEV_TOP_FLOOR) ||
		(travel == ELEV_DIR_DOWN && cur_floor <= ELEV_BOTTOM_FLOOR)) {
		elevator_stopAll();
	}
}

static void elevator_doorProcess(void)
{
	if (state != ELEV_STATE_DOOR) return;
	if (HAL_GetTick() - door_start_ms < ELEV_DOOR_MS) return;

	if (travel == ELEV_DIR_STOP) {
		travel = elevator_dirToAnyRequest();   
	}

	if (travel == ELEV_DIR_STOP) {
		state = ELEV_STATE_IDLE;
	}
	else {
		elevator_depart();
	}
}

static void elevator_motorProcess(void)
{
	static uint32_t stepTick = 0;

	uint32_t now = HAL_GetTick();

	if (state != ELEV_STATE_MOVING && state != ELEV_STATE_HOMING) return;

	if (now - move_start_ms >= ELEV_MOVE_TIMEOUT_MS) {
		elevator_stopAll();
		return;
	}

	if (now - stepTick < ELEV_STEP_INTERVAL_MS) return;

	stepTick = now;

	if (travel == ELEV_DIR_UP) StepMotor_stepPhase(&motor, ELEV_UP_MOTOR_DIR);
	else                       StepMotor_stepPhase(&motor, ELEV_DOWN_MOTOR_DIR);
}

void elevator_task(void)
{
	elevator_buttonProcess();
	elevator_sensorProcess();
	elevator_doorProcess();
	elevator_motorProcess();
}
