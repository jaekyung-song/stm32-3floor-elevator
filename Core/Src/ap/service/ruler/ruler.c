/*
 * ruler.c
 *
 *  Created on: 2026. 11. 5.
 *      Author: kccistc
 *
 *
 *
 */

#include "ruler.h"
#include "../../../driver/HCSR04/HCSR04.h"
#include <stdio.h>
#include <stdbool.h>

#define TRIG_PORT			GPIOC
#define TRIG_PIN			GPIO_PIN_5
#define ECHO_PORT			GPIOC
#define ECHO_PIN			GPIO_PIN_6
#define RULER_TIMER			&htim10

#define RULER_SAMPLE_MS		30		
#define RULER_WINDOW_MS		100		
#define RULER_BUF_SIZE		8		

#define DIST_NONE			RULER_DIST_NONE	

extern TIM_HandleTypeDef htim10;

static uint32_t echo_us = 0;
static bool start_flag = false;
static hcsr04_status_t hcsr04_status;

static uint16_t sample_buf[RULER_BUF_SIZE];
static uint8_t  sample_cnt = 0;
static uint16_t disp_value = DIST_NONE;		
static ruler_dir_t ruler_dir = RULER_DIR_FREE;

void ruler_init(void)
{
	HCSR04_init(TRIG_PORT, TRIG_PIN, ECHO_PORT, ECHO_PIN, RULER_TIMER);
}

void ruler_request(void)
{
	hcsr04_status_t state_start = HCSR04_start();
	if (state_start != HCSR04_ERR_BUSY) {
		start_flag = true;
	}
}

uint16_t ruler_getDistance(void)
{
	return disp_value;
}

static uint16_t median3(uint16_t a, uint16_t b, uint16_t c)
{
	if ((a <= b && b <= c) || (c <= b && b <= a)) return b;
	if ((b <= a && a <= c) || (c <= a && a <= b)) return a;
	return c;
}

static void ruler_addSample(uint16_t cm)
{
	if (sample_cnt < RULER_BUF_SIZE) {
		sample_buf[sample_cnt++] = cm;
	}
}

static void ruler_decide(void)
{
	uint16_t result;

	if (sample_cnt == 0) {
		if (disp_value != DIST_NONE) {
			disp_value = DIST_NONE;
		}
		return;
	}

	bool all_same = true;
	for (int i = 1; i < sample_cnt; i++) {
		if (sample_buf[i] != sample_buf[0]) {
			all_same = false;
			break;
		}
	}

	if (all_same) {
		result = sample_buf[0];
	}
	else if (sample_cnt >= 3) {
		result = median3(sample_buf[sample_cnt-3], sample_buf[sample_cnt-2], sample_buf[sample_cnt-1]);
	}
	else {
		sample_cnt = 0;
		return;
	}

	sample_cnt = 0;

	if (disp_value != DIST_NONE) {
		if (ruler_dir == RULER_DIR_INC && result < disp_value) return;
		if (ruler_dir == RULER_DIR_DEC && result > disp_value) return;
	}

	if (result != disp_value) {
		disp_value = result;
	}
}

void ruler_task(void)
{
	static uint32_t reqTick = 0;
	static uint32_t winTick = 0;
	uint32_t now = HAL_GetTick();

	if (now - reqTick >= RULER_SAMPLE_MS) {
		reqTick = now;
		ruler_request();
	}

	hcsr04_status = HCSR04_getResult(&echo_us);

	if (start_flag == true && hcsr04_status != HCSR04_IN_PROGRESS) {
		start_flag = false;
		if (hcsr04_status == HCSR04_OK) {
			ruler_addSample((uint16_t)(echo_us * 17 / 1000));
		}
	}

	if (now - winTick >= RULER_WINDOW_MS) {
		winTick = now;
		ruler_decide();
	}
}

void ruler_ISR(void)
{
	HCSR04_echoISR();
}

void ruler_setDirection(ruler_dir_t dir)
{
	ruler_dir = dir;
}
