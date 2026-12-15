/* Host shim: actual MCU UART parser and remote service; mocked HAL and plant. */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "Core/Src/driver/uart_protocol/uart_protocol.c"
#include "Core/Src/ap/service/remote/remote.c"

UART_HandleTypeDef huart2 = {USART2};
static uint8_t *rx_target;
static uint8_t tx_capture[256];
static unsigned tx_count;
static int requested_floor, accept_call, floor_now, temp_valid;
static uint16_t distance_now;

int HAL_UART_Receive_IT(UART_HandleTypeDef *h, uint8_t *buf, uint16_t n)
{ (void)h; (void)n; rx_target=buf; return 0; }
int HAL_UART_Transmit(UART_HandleTypeDef *h, uint8_t *buf, uint16_t n, uint32_t timeout)
{
    (void)h; (void)timeout;
    if (tx_count+n>sizeof(tx_capture)) return 1;
    memcpy(tx_capture+tx_count,buf,n); tx_count+=n; return 0;
}
bool elevator_request(int floor)
{ requested_floor=floor; return accept_call && floor>=0 && floor<3; }
int elevator_getFloor(void) { return floor_now; }
elev_dir_t elevator_getDir(void) { return ELEV_DIR_UP; }
elev_state_t elevator_getState(void) { return ELEV_STATE_MOVING; }
uint8_t elevator_getRequestMask(void) { return 5; }
uint16_t ruler_getDistance(void) { return distance_now; }
bool tempHumid_get(uint8_t *t,uint8_t *dec,uint8_t *h)
{ *t=24; *dec=5; *h=19; return temp_valid; }
void timeClock_getDateTime(ds3231_datetime_t *dt)
{
    *dt=(ds3231_datetime_t){.time={29,10,0},.date={6,6,11,26}};
}
void host_reset(void)
{
    tx_count=0; requested_floor=-99; accept_call=1; floor_now=1;
    temp_valid=1; distance_now=25; remote_init();
}
void host_feed(uint8_t byte)
{ *rx_target=byte; HAL_UART_RxCpltCallback(&huart2); }
void host_error(void) { HAL_UART_ErrorCallback(&huart2); }
void host_run(void) { remote_task(); }
unsigned host_tx_size(void) { return tx_count; }
unsigned host_tx_byte(unsigned i) { return tx_capture[i]; }
int host_requested_floor(void) { return requested_floor; }
void host_accept(int yes) { accept_call=yes; }
void host_unknown(void) { floor_now=-1; distance_now=0xffff; temp_valid=0; }
