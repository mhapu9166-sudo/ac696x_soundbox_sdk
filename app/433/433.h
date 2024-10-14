/*
 * @Author: ShiQiang shiqiang@zh-jieli.com
 * @Date: 2024-10-10 14:41:48
 * @LastEditors: ShiQiang shiqiang@zh-jieli.com
 * @LastEditTime: 2024-10-14 10:53:43
 * @FilePath: \ac696x_soundbox_sdk\app\433\433.h
 * @Description: 
 * 
 * Copyright (c) 2024 by 深圳市杰理微电子股份有限公司, All Rights Reserved. 
 */
#ifndef __443_H__
#define __443_H__
#include "433/EV1527/EV1527.h"

#define U_SPLICING_AB(A,B)      A#B
#define U_SPLICING_ABC(A,B,C) A##B##C


#define RF_PIN  IO_PORTC_05
/***************************定时器**************************************/
#define TIMER_NUM    5
#define _TIMER_SFR(ch) JL_TIMER##ch
#define MY_MHz(a)	(a*1000000L)
#define	CROSSOVER_VALUE_5	(5)//48MHz
#define	CROSSOVER_VALUE_6	(6)//24MHz
#define	CROSSOVER_VALUE_7	(7)//12MHz
#define CROSSOVER_VALUE		CROSSOVER_VALUE_5
#define CLOCK_SOURCE_VALUE(A)	((CROSSOVER_VALUE_5==A)?(MY_MHz(48)):((CROSSOVER_VALUE_6)==6)?MY_MHz(24):MY_MHz(12))

#if (defined(TIMER_NUM) && 0==TIMER_NUM)
#define RF_TIMER                    TIMER0
#define RF_IRQ_TIME_IDX             IRQ_TIME0_IDX
#define RF_TIME_REG                 JL_TIMER0
#elif  (defined(TIMER_NUM) && 1==TIMER_NUM)
#define RF_TIMER                    TIMER1
#define RF_IRQ_TIME_IDX             IRQ_TIME1_IDX
#define RF_TIME_REG                 JL_TIMER1
#define RF_IOMAP_TIME_CIN_IOS       (17)//PAA_24M
#elif  (defined(TIMER_NUM) && 2==TIMER_NUM)
#define RF_TIMER                    TIMER2
#define RF_IRQ_TIME_IDX             IRQ_TIME2_IDX
#define RF_TIME_REG                 JL_TIMER2
#elif  (defined(TIMER_NUM) && 3==TIMER_NUM)
#define RF_TIMER                    TIMER3
#define RF_IRQ_TIME_IDX             IRQ_TIME3_IDX
#define RF_TIME_REG                 JL_TIMER3
#define RF_IOMAP_TIME_CIN_IOS       (19)//PAA_12M
#elif  (defined(TIMER_NUM) && 4==TIMER_NUM)
#define RF_TIMER                    TIMER4
#define RF_IRQ_TIME_IDX             IRQ_TIME4_IDX
#define RF_TIME_REG                 JL_TIMER4
#elif  (defined(TIMER_NUM) && 5==TIMER_NUM)
#define RF_TIMER                    TIMER5
#define RF_IRQ_TIME_IDX             IRQ_TIME5_IDX
#define RF_TIME_REG                 JL_TIMER5
#define RF_IOMAP_TIME_CIN_IOS       (21)//PLL_12M
#endif
#define RF_FLT_OUTPUT_TIMER_SEL()		SFR(JL_IOMAP->CON0, 5, 3, RF_TIMER)

#define MY_SIZEOF(A) (sizeof(A)/sizeof(A[0]))

// typedef struct {
//     u32 cn;
//     bool vol;
// }RF_CODE;

// #define rf_timer_cn_init(ch,us,fun)  \
//     _TIMER_SFR(ch)->CON =0;                      \
//     _TIMER_SFR(ch)->PRD =0;                      \
//     request_irq(IRQ_TIME##ch##_IDX, 7, fun, 0); \
// 	SFR(_TIMER_SFR(ch)->CON, 10, 4, CROSSOVER_VALUE);                      \
//     SFR(_TIMER_SFR(ch)->CON, 4, 4, 0);                       \
// 	_TIMER_SFR(ch)->CNT = 0;                                     \
// 	_TIMER_SFR(ch)->PRD = (CLOCK_SOURCE_VALUE(CROSSOVER_VALUE) / 1000000)  * us;	       \
// 	_TIMER_SFR(ch)->CON |= BIT(14);                              \
// 	_TIMER_SFR(ch)->CON |= BIT(0);
typedef void (*Function)(void);

void u_rf_433_init(void);
void u_p_data(u32 *decode);
#endif