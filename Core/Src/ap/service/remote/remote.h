/*
 * remote.h
 *
 *  Created on: 2026. 11. 6.
 *      Author: kccistc
 *
 *
 *
 */

#ifndef SRC_AP_SERVICE_REMOTE_REMOTE_H_
#define SRC_AP_SERVICE_REMOTE_REMOTE_H_

#include "stm32f4xx_hal.h"

#define CMD_ELEV_CALL			0x40
#define CMD_ELEV_STATUS_REQ		0x41
#define CMD_TIME_REQ			0x50

/* ---------------- API ---------------- */
void remote_init(void);       
void remote_task(void);       

#endif /* SRC_AP_SERVICE_REMOTE_REMOTE_H_ */
