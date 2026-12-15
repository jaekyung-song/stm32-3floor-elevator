/*
 * remote.c
 *
 *  Created on: 2026. 11. 6.
 *      Author: kccistc
 *
 */

#include "remote.h"
#include "../../../driver/uart_protocol/uart_protocol.h"
#include "../elevator/elevator.h"
#include "../ruler/ruler.h"
#include "../tempHumid/tempHumid.h"
#include "../timeClock/timeClock.h"
#include <string.h>

#define REMOTE_QUE_SIZE		4		

typedef struct {
	uint8_t cmd;
	uint8_t len;
	uint8_t payload[PKT_MAX_LEN];
} remote_packet_t;

extern UART_HandleTypeDef huart2;

static remote_packet_t que[REMOTE_QUE_SIZE];
static volatile uint8_t que_head = 0;		
static volatile uint8_t que_tail = 0;		


static void remote_onPacket(uint8_t cmd, uint8_t *payload, uint8_t payload_len)
{
	uint8_t next = (que_head + 1) % REMOTE_QUE_SIZE;
	if (next == que_tail) return;			

	if (payload_len > PKT_MAX_LEN) payload_len = PKT_MAX_LEN;
	que[que_head].cmd = cmd;
	que[que_head].len = payload_len;
	memcpy(que[que_head].payload, payload, payload_len);
	que_head = next;
}

static void remote_reply1(uint8_t cmd, uint8_t value)
{
	UART_protocol_send(cmd | 0x80, &value, 1);
}

static void remote_handle(const remote_packet_t *p)
{
	uint8_t tx[8];

	switch (p->cmd) {
	case CMD_ELEV_CALL: {
		bool ok = (p->len >= 1) && elevator_request((int)p->payload[0] - 1);
		remote_reply1(p->cmd, ok ? RSP_OK : RSP_ERR);
		break;
	}
	case CMD_ELEV_STATUS_REQ: {
		int floor = elevator_getFloor();
		uint16_t dist = ruler_getDistance();
		tx[0] = (floor == ELEV_FLOOR_NONE) ? 0 : (uint8_t)(floor + 1);
		tx[1] = (uint8_t)elevator_getDir();
		tx[2] = (uint8_t)elevator_getState();
		tx[3] = elevator_getRequestMask();
		tx[4] = (uint8_t)(dist >> 8);
		tx[5] = (uint8_t)(dist & 0xFF);
		UART_protocol_send(p->cmd | 0x80, tx, 6);
		break;
	}
	case CMD_TEMP_HUMID_REQ: {
		uint8_t t_int, t_dec, h_int;
		if (tempHumid_get(&t_int, &t_dec, &h_int)) {
			tx[0] = t_int;
			tx[1] = t_dec;
			tx[2] = h_int;
			tx[3] = 0;
			UART_protocol_send(p->cmd | 0x80, tx, 4);
		}
		else {
			remote_reply1(p->cmd, RSP_ERR);		
		}
		break;
	}
	case CMD_DISTANCE_REQ: {
		uint16_t dist = ruler_getDistance();
		tx[0] = (uint8_t)(dist >> 8);
		tx[1] = (uint8_t)(dist & 0xFF);
		UART_protocol_send(p->cmd | 0x80, tx, 2);
		break;
	}
	case CMD_TIME_REQ: {
		ds3231_datetime_t dt;
		timeClock_getDateTime(&dt);
		tx[0] = dt.date.year;
		tx[1] = dt.date.month;
		tx[2] = dt.date.date;
		tx[3] = dt.date.day;
		tx[4] = dt.time.hour;
		tx[5] = dt.time.min;
		tx[6] = dt.time.sec;
		UART_protocol_send(p->cmd | 0x80, tx, 7);
		break;
	}
	default:
		remote_reply1(p->cmd, RSP_ERR);			
		break;
	}
}

void remote_init(void)
{
	que_head = 0;
	que_tail = 0;
	UART_protocol_init(&huart2, remote_onPacket);
}

void remote_task(void)
{
	while (que_tail != que_head) {
		remote_handle(&que[que_tail]);
		que_tail = (que_tail + 1) % REMOTE_QUE_SIZE;
	}
}
