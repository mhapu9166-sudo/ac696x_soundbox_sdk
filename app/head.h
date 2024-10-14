/*
 * @Author: ShiQiang shiqiang@zh-jieli.com
 * @Date: 2024-10-10 14:41:39
 * @LastEditors: ShiQiang shiqiang@zh-jieli.com
 * @LastEditTime: 2024-10-12 21:41:06
 * @FilePath: \ac696x_soundbox_sdk\app\head.h
 * @Description: 
 * 
 * Copyright (c) 2024 by 深圳市杰理微电子股份有限公司, All Rights Reserved. 
 */


#ifndef __HEAD_H__
#define __HEAD_H__

#include "asm/br25.h"
#include "asm/gpio.h"
#include "asm/irflt.h"
#include "asm/hwi.h"
#include "asm/cpu.h"

#include "key_event_deal.h"
#include "app_msg.h"
#include "generic/typedef.h"


#define UAT(x)           __attribute__((section(#x)))//使用section属性来将函数放置在特定的段中
#define AT_RF_RAM_CODE UAT(.volatile_ram_code)

#include "433/433.h"
#include "app.h"
#endif