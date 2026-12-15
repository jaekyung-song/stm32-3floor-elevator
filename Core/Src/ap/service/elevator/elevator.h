/*
 * elevator.h
 *
 *  Created on: 2026. 11. 6.
 *      Author: kccistc
 *
 */

#ifndef SRC_AP_SERVICE_ELEVATOR_ELEVATOR_H_
#define SRC_AP_SERVICE_ELEVATOR_ELEVATOR_H_

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

#define ELEV_FLOOR_COUNT	3
#define ELEV_FLOOR_NONE		(-1)	

typedef enum {
	ELEV_DIR_STOP = 0,
	ELEV_DIR_UP,
	ELEV_DIR_DOWN
} elev_dir_t;

typedef enum {
	ELEV_STATE_IDLE = 0,    
	ELEV_STATE_MOVING,      
	ELEV_STATE_DOOR,        
	ELEV_STATE_HOMING       
} elev_state_t;

/* ---------------- API ---------------- */
void elevator_init(void);              
void elevator_task(void);              
bool elevator_request(int floor);      
int  elevator_getFloor(void);          
elev_dir_t elevator_getDir(void);      
elev_state_t elevator_getState(void);  
uint8_t elevator_getRequestMask(void); 

#endif /* SRC_AP_SERVICE_ELEVATOR_ELEVATOR_H_ */
