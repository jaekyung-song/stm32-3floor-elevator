/* Host-only supplementary verification of original ruler.c. */
#include <stdio.h>
#include <stdlib.h>
#include "Core/Src/ap/service/ruler/ruler.c"

GPIO_TypeDef fake_gpio;
TIM_HandleTypeDef htim10;
static uint32_t tick, echo;
uint32_t HAL_GetTick(void) { return tick; }
void HCSR04_init(GPIO_TypeDef*a,uint16_t b,GPIO_TypeDef*c,uint16_t d,TIM_HandleTypeDef*e){}
hcsr04_status_t HCSR04_start(void) { return HCSR04_OK; }
hcsr04_status_t HCSR04_getResult(uint32_t *us) { *us=echo; return HCSR04_OK; }
void HCSR04_echoISR(void){}

int main(void) {
    unsigned n=0, failures=0, max_error=0;
    unsigned long long total_error=0;
    ruler_setDirection(RULER_DIR_FREE);
    for (echo=1000; echo<=23000; ++echo) {
        /* One independent synthetic window; use the real task conversion. */
        tick += 100;
        ruler_task();
        unsigned actual=ruler_getDistance();
        unsigned reference_millicm=echo*17U;
        unsigned expected=reference_millicm/1000U;
        if(actual!=expected) ++failures;
        unsigned err=(unsigned)llabs((long long)actual*1000-reference_millicm);
        if(err>max_error) max_error=err;
        total_error+=err;
        ++n;
    }
    printf("Conversion: %u/%u PASS; MAE %.6f cm; max error %.3f cm\n",
           n-failures,n,(double)total_error/n/1000,max_error/1000.0);
    const uint16_t windows[][3]={{50,50,110},{2,50,50},{49,50,51},
                                 {48,51,95},{50,20,49},{51,51,50}};
    const uint16_t expected[]={50,50,50,51,49,51};
    unsigned raw_error=0, filtered_error=0, m=sizeof(windows)/sizeof(windows[0]);
    unsigned filter_failures=0;
    for(unsigned i=0;i<m;++i) {
        for(unsigned j=0;j<3;++j) ruler_addSample(windows[i][j]);
        ruler_decide();
        unsigned actual=ruler_getDistance();
        if(actual!=expected[i]) ++filter_failures;
        raw_error+=abs((int)windows[i][2]-50);
        filtered_error+=abs((int)actual-50);
        printf("Window %u: [%u,%u,%u] last=%u filtered=%u %s\n",i+1,
               windows[i][0],windows[i][1],windows[i][2],windows[i][2],
               actual,actual==expected[i]?"PASS":"FAIL");
    }
    printf("Filter: %u/%u PASS; last-sample MAE %.3f cm; filtered MAE %.3f cm\n",
           m-filter_failures,m,(double)raw_error/m,(double)filtered_error/m);
    return failures||filter_failures;
}
