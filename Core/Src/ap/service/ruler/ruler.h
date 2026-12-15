/*
 * ruler.h
 *
 *  Created on: 2026. 11. 5.
 *      Author: kccistc
 */

#ifndef SRC_AP_SERVICE_RULER_RULER_H_
#define SRC_AP_SERVICE_RULER_RULER_H_

#include "stm32f4xx_hal.h"
#include <stdint.h>

#define RULER_DIST_NONE		0xFFFF		

typedef enum {
	RULER_DIR_FREE = 0,		
	RULER_DIR_INC,			
	RULER_DIR_DEC			
} ruler_dir_t;

/* ---------------- API ---------------- */
void ruler_init(void);                   
void ruler_request(void);                
uint16_t ruler_getDistance(void);       
void ruler_task(void);                   
void ruler_ISR(void);
void ruler_setDirection(ruler_dir_t dir); 

#endif /* SRC_AP_SERVICE_RULER_RULER_H_ */
