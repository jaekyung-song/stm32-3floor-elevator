
#include <stdio.h>
#include "Core/Src/ap/service/ruler/ruler.c"
GPIO_TypeDef fake_gpio;
TIM_HandleTypeDef htim10;
static uint32_t tick;
static hcsr04_status_t status;
static uint32_t echo;
uint32_t HAL_GetTick(void){return tick;}
void HCSR04_init(GPIO_TypeDef*a,uint16_t b,GPIO_TypeDef*c,uint16_t d,TIM_HandleTypeDef*e){}
hcsr04_status_t HCSR04_start(void){return HCSR04_OK;}
hcsr04_status_t HCSR04_getResult(uint32_t *us){*us=echo;return status;}
void HCSR04_echoISR(void){}
static int pass=0,total=0;
#define TEST(name, condition) do {total++; if(condition){pass++;printf("PASS %s\n",name);}else printf("FAIL %s\n",name);}while(0)
static void feed(uint16_t a,uint16_t b,uint16_t c){ruler_addSample(a);ruler_addSample(b);ruler_addSample(c);ruler_decide();}
int main(void){
 TEST("initial unknown",ruler_getDistance()==RULER_DIST_NONE);
 ruler_addSample(12);ruler_decide();TEST("single value",ruler_getDistance()==12);
 feed(24,31,25);TEST("median",ruler_getDistance()==25);
 ruler_addSample(30);ruler_addSample(31);ruler_decide();TEST("two differing hold",ruler_getDistance()==25);
 ruler_addSample(30);ruler_addSample(30);ruler_decide();TEST("two identical",ruler_getDistance()==30);
 ruler_setDirection(RULER_DIR_INC);feed(25,24,26);TEST("ascending reject decrease",ruler_getDistance()==30);
 feed(31,32,33);TEST("ascending accept increase",ruler_getDistance()==32);
 ruler_setDirection(RULER_DIR_DEC);feed(35,36,37);TEST("descending reject increase",ruler_getDistance()==32);
 feed(28,27,29);TEST("descending accept decrease",ruler_getDistance()==28);
 ruler_setDirection(RULER_DIR_FREE);feed(40,41,42);TEST("stationary unrestricted",ruler_getDistance()==41);
 ruler_decide();TEST("empty window unknown",ruler_getDistance()==RULER_DIST_NONE);
 status=HCSR04_OK;echo=1000;tick=30;ruler_task();tick=60;ruler_task();tick=90;ruler_task();tick=100;ruler_task();
 TEST("task converts 1000us to 17cm",ruler_getDistance()==17);
 status=HCSR04_ERR_NO_ECHO;tick=130;ruler_task();tick=160;ruler_task();tick=190;ruler_task();tick=200;ruler_task();
 TEST("task ignores failed echoes",ruler_getDistance()==RULER_DIST_NONE);
 printf("%d/%d\n",pass,total);return pass==total?0:1;
}
