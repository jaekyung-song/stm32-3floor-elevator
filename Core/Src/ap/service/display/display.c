/*
 * display.c
 *
 *  Created on: 2026. 11. 6.
 *      Author: kccistc
 *
 *
 */

#include "display.h"
#include "../../../driver/lcd/lcd.h"
#include "../elevator/elevator.h"
#include "../ruler/ruler.h"
#include "../timeClock/timeClock.h"
#include "../tempHumid/tempHumid.h"
#include <stdio.h>
#include <string.h>

#define LCD_COLS				16
#define DISPLAY_PERIOD_MS		100		
#define DISPLAY_PAGE_MS			5000	

typedef enum {
	PAGE_DATE = 0,
	PAGE_TIME,
	PAGE_TEMP_HUMID,
	PAGE_COUNT
} display_page_t;

extern I2C_HandleTypeDef hi2c1;

static char line_cache[2][LCD_COLS + 1];	
static display_page_t page = PAGE_DATE;
static uint32_t page_tick = 0;


static void display_writeLine(uint8_t row, const char *text)
{
	char buf[LCD_COLS + 1];

	snprintf(buf, sizeof(buf), "%-16s", text);
	if (strcmp(buf, line_cache[row]) == 0) return;

	strcpy(line_cache[row], buf);
	Lcd_writeStringXY(row, 0, buf);
}

static void display_makeTopLine(char *out, size_t size)
{
	char floor_str[4];
	char dist_str[12];

	int floor = elevator_getFloor();
	if (floor == ELEV_FLOOR_NONE) snprintf(floor_str, sizeof(floor_str), "--");
	else                          snprintf(floor_str, sizeof(floor_str), "%dF", floor + 1);

	uint16_t dist = ruler_getDistance();
	if (dist == RULER_DIST_NONE) snprintf(dist_str, sizeof(dist_str), "-- cm");
	else {
		if (dist > 999) dist = 999;
		snprintf(dist_str, sizeof(dist_str), "%u cm", dist);
	}

	snprintf(out, size, "%-4s%12s", floor_str, dist_str);
}

static void display_makeBottomLine(char *out, size_t size)
{
	static const char *str_day[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
	ds3231_datetime_t dt;

	switch (page) {
	case PAGE_DATE: {
		timeClock_getDateTime(&dt);
		uint8_t d = dt.date.day;
		const char *day = (d >= 1 && d <= 7) ? str_day[d - 1] : "---";
		snprintf(out, size, "20%02u-%02u-%02u [%s]",
				dt.date.year, dt.date.month, dt.date.date, day);
		break;
	}
	case PAGE_TIME: {
		timeClock_getDateTime(&dt);
		uint8_t h12 = dt.time.hour % 12;
		if (h12 == 0) h12 = 12;
		snprintf(out, size, "%02u:%02u:%02u %s",
				h12, dt.time.min, dt.time.sec, (dt.time.hour < 12) ? "am" : "pm");
		break;
	}
	case PAGE_TEMP_HUMID: {
		uint8_t t_int, t_dec, h_int;
		if (tempHumid_get(&t_int, &t_dec, &h_int)) {
			snprintf(out, size, "T:%02u.%1uC  H:%02u%%", t_int, t_dec, h_int);
		}
		else {
			snprintf(out, size, "T:--.-C  H:--%%");
		}
		break;
	}
	default:
		out[0] = '\0';
		break;
	}
}

void display_init(void)
{
	Lcd_init(&hi2c1);

	line_cache[0][0] = '\0';
	line_cache[1][0] = '\0';
	page = PAGE_DATE;
	page_tick = HAL_GetTick();
}

void display_task(void)
{
	static uint32_t prevTime = 0;
	char line[LCD_COLS + 8];
	uint32_t now = HAL_GetTick();

	if (now - prevTime < DISPLAY_PERIOD_MS) return;
	prevTime = now;

	if (now - page_tick >= DISPLAY_PAGE_MS) {
		page_tick = now;
		page = (display_page_t)((page + 1) % PAGE_COUNT);
	}

	display_makeTopLine(line, sizeof(line));
	display_writeLine(0, line);

	display_makeBottomLine(line, sizeof(line));
	display_writeLine(1, line);
}
