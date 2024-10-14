/*
 * @Author: ShiQiang shiqiang@zh-jieli.com
 * @Date: 2024-10-10 14:43:37
 * @LastEditors: ShiQiang shiqiang@zh-jieli.com
 * @LastEditTime: 2024-10-14 11:11:43
 * @FilePath: \ac696x_soundbox_sdk\app\433\EV1527\EV1527.c
 * @Description: 
 * 
 * Copyright (c) 2024 by 深圳市杰理微电子股份有限公司, All Rights Reserved. 
 */
#include "head.h"

// https://bbs.21ic.com/data/attachment/forum/202106/07/133451w11ocesr59r93rrt.jpg
//1527编码
//同步+地址（C0-C19）+开关（D0 D1 D2 D3）
//同步   _|——|____________________|
//时间   _|1T|________31T_________|
//DATA(H)_|————————|__|
//       _|———3T———|1T|
//DATA(L)_|——|________|
//       _|1T|———3T———|

#define RF_CODE_W   0
#define RF_CODE_R   1
#define RF_SYNC_CODE    (1)
#define RF_DDR_CODE     (20)
#define RF_DATA_CODE    (4)
#define RF_BIT_WIDTH    (2)//Bit width 每个bit编码1/0都是由两个计数单位组成
//RF_1527_DATA_LEN 同步+地址（C0-C19）+开关（D0 D1 D2 D3）
#define RF_1527_DATA_LEN ((RF_SYNC_CODE+RF_DDR_CODE+RF_DATA_CODE)*RF_BIT_WIDTH)
#define RF_SYNC_CODE_LEN  (RF_SYNC_CODE*RF_BIT_WIDTH)
RF_CODE code[2][RF_1527_DATA_LEN]={0};

/**
 * 开启RF_PRINTF_FIL_CN_VOL_EN宏之后会打印如下数据
 * RF_FIL_CN_VOL该宏根据[L X, H Y]  X,Y有效的计数值设置一个合理的最大值 超过该值为非地址码/key码
 */
// [00:00:13.515]i=0 [L 59, H 20] 1
// [00:00:13.515]i=1 [L 40, H 61] 0
// [00:00:13.515]i=2 [L 19, H 60] 0
// [00:00:13.516]i=3 [L 20, H 19] 0
// [00:00:13.516]i=4 [L 59, H 20] 1
// [00:00:13.516]i=5 [L 59, H 20] 1

#define RF_PRINTF_FIL_CN_VOL_EN 0//打印所有计数值 确认滤波参数
#define RF_FIL_CN_VOL  (80)//Filtering coefficient /**设置好时钟源的时钟以及分频参数和波特率之后，根据具体的的计数值填写该参数*/

/**
 * ev 1527 解码
 */
AT_RF_RAM_CODE
u32 u_ev1527_decode(RF_CODE *ucode){
//1527编码
//同步+地址（C0-C19）+开关（D0 D1 D2 D3）
//同步   _|——|____________________|
//时间   _|1T|________31T_________|
//DATA(H)_|————————|__|
//       _|———3T———|1T|
//DATA(L)_|——|________|
//       _|1T|———3T———|
    u32 code=0;
    #if (defined(RF_PRINTF_FIL_CN_VOL_EN)&&RF_PRINTF_FIL_CN_VOL_EN)
    bool flag=0;
    #endif
    for(int i=(0);;){
        #if (defined(RF_PRINTF_FIL_CN_VOL_EN)&&RF_PRINTF_FIL_CN_VOL_EN)
         flag=0;
        #endif
        if(ucode[i].cn>ucode[i+1].cn){
            if((ucode[i+1].cn/4+ucode[i].cn)/ucode[i+1].cn>=3){
                code|=1;
                #if (defined(RF_PRINTF_FIL_CN_VOL_EN)&&RF_PRINTF_FIL_CN_VOL_EN)
                flag=1;
                #endif
            }
        }
        #if (defined(RF_PRINTF_FIL_CN_VOL_EN)&&RF_PRINTF_FIL_CN_VOL_EN)
        printf("i=%d [%c %d, %c %d] %d\r\n",i/2,
        ucode[i].vol?'H':'L',ucode[i].cn,
        ucode[i+1].vol?'H':'L',ucode[i+1].cn,
        flag);
        #endif
        i+=RF_BIT_WIDTH;
        if(i<(RF_1527_DATA_LEN)){
            code=code<<1;
        }else{
            break;
        }
    }
    #if (defined(RF_PRINTF_FIL_CN_VOL_EN)&&RF_PRINTF_FIL_CN_VOL_EN)
    printf("code=0x%x user code(addr)=0x%x code key=%x  \r\n",code,(code)>>4,(code)&0XF);
    #endif
    return code;
}

/**
 * 循环计数
 */
AT_RF_RAM_CODE
void u_ev1527_fun(void){
    static u8 offset=0;
    static bool old_vol=0;
    bool vol=!(!gpio_read(RF_PIN));
    static u8 cn=0;

    RF_TIME_REG->CON |= BIT(14);
    
    //io口电平有变化
    if(old_vol!=vol){
        old_vol=vol;
        #if (defined(RF_PRINTF_FIL_CN_VOL_EN)&&RF_PRINTF_FIL_CN_VOL_EN)
        cn++;
        #else
        //滤波同步头
        if(code[RF_CODE_W][offset].cn<RF_FIL_CN_VOL){
            cn++;
        }else{
            cn=0;
        }
        #endif
        //累计一个数据包
        if(cn>=(RF_1527_DATA_LEN-RF_SYNC_CODE_LEN)){
            u32 map_offset_1=(offset+(RF_1527_DATA_LEN-cn-1))%RF_1527_DATA_LEN;
            u32 map;
            cn=0;
            for(int i=0;i<RF_1527_DATA_LEN;i++){
                map=(map_offset_1+i)%RF_1527_DATA_LEN;
                code[RF_CODE_R][i]=code[RF_CODE_W][map];
            }
            #if (defined(RF_PRINTF_FIL_CN_VOL_EN)&&RF_PRINTF_FIL_CN_VOL_EN)
            u_ev1527_decode(code[1]);
            #else
            // app_task_put_key_msg(U_TEST, code[1]);
            app_task_put_key_msg(U_TEST_P, code[RF_CODE_R]);
            #endif
        }
        
        //下一个计数
        offset=(offset+1)%RF_1527_DATA_LEN;
        code[RF_CODE_W][offset].cn=0;
        code[RF_CODE_W][offset].vol=vol;
    }else{//计数
        code[RF_CODE_W][offset].cn++;
    }

}
