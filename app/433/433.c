/*
 * @Author: ShiQiang shiqiang@zh-jieli.com
 * @Date: 2024-10-10 14:43:15
 * @LastEditors: ShiQiang shiqiang@zh-jieli.com
 * @LastEditTime: 2024-10-14 10:55:26
 * @FilePath: \ac696x_soundbox_sdk\app\433\433.c
 * @Description: 
 * 
 * Copyright (c) 2024 by 深圳市杰理微电子股份有限公司, All Rights Reserved. 
 */
#include "head.h"

AT_RF_RAM_CODE
Function handler=NULL;


void u_p_data(u32 *decode){
    printf("code=0x%x user code(addr)=0x%x code key=%x  \r\n",*decode,(*decode)>>4,(*decode)&0XF);
}

___interrupt
AT_RF_RAM_CODE
void rf_timer_ir_isr(void){
    RF_TIME_REG->CON |= BIT(14);

    if(handler){
        handler();
    }

}

static void u_433_timer_init(u32 us,Function fun){
    RF_TIME_REG->CON =0;
    RF_TIME_REG->PRD =0;
	SFR(RF_TIME_REG->CON, 10, 4, CROSSOVER_VALUE);
    SFR(RF_TIME_REG->CON, 4, 4, 0);
	RF_TIME_REG->CNT = 0;            
	RF_TIME_REG->PRD = (CLOCK_SOURCE_VALUE(CROSSOVER_VALUE) / 1000000)  * us;
	RF_TIME_REG->CON |= BIT(14);
	RF_TIME_REG->CON |= BIT(0);
    
    handler=fun;
    request_irq(RF_IRQ_TIME_IDX, 5, rf_timer_ir_isr, 0);
}

static void u_433_pin_init(u32 pin){
    gpio_direction_input(pin);
    gpio_set_pull_down(pin, 0);
    gpio_set_pull_up(pin, 1);
    gpio_set_die(pin, 1);
}
void u_rf_433_init(void){
    clk_set("sys", 192 * 1000000L);
    
    u_433_pin_init(RF_PIN);

    #ifdef U_RF_EV1527_MODE
    u_433_timer_init(20,u_ev1527_fun);
    #endif
}