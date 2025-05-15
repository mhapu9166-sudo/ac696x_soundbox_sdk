/*
 * @Author: zhongyichun 23766424@qq.com
 * @Date: 2024-10-14 10:18:47
 * @LastEditors: zhongyichun 23766424@qq.com
 * @LastEditTime: 2024-11-13 13:37:25
 * @FilePath: \jl701n_soundbox_release_v1.4.2_20240929\apps\common\third_party_profile\jieli\rcsp\server_data_handle\include\rcsp_cmd_user.h
 * @Description: 
 * 
 * Copyright (c) 2024 by ${git_name_email}, All Rights Reserved. 
 */
#ifndef __RCSP_CMD_USER_H__
#define __RCSP_CMD_USER_H__

#include "typedef.h"
#include "JL_rcsp_protocol.h"

#define USER_CMD_MIC_CONNECTION             0x02 ///zyc 2024-11-13 0x01
// #define USER_CMD_DEVICE_MODE_SWITCH         0x02
#define USER_CMD_SCREEN_BRIGHTNESS_ADJUST   0x03
#define USER_CMD_LANGUAGE_CHANGE            0x04
#define USER_CMD_LOCK_SCREEN_WALLPAPER      0x05
#define USER_CMD_MIC_EFFECT                 0x06
#define USER_CMD_RGB_VALUE                  0x07
#define USER_CMD_COUNTDOWM_TIME             0x08
#define USER_CMD_EQ_MODE                    0x09


enum{
    CUSTOM_OUT_STATUS = 0,
    CUSTOM_IN_STATUS,
};

enum{
    CUSTOM_BT_MODE = 0,
    CUSTOM_TF_MODE,
    CUSTOM_LINEIN_MODE,
    CUSTOM_USB_MODE,
    CUSTOM_MAX_MODE,
};

typedef struct {
    u8 effect_mode;
    u8 mic_vol;
    u8 accpmpamiment_vol;
    u8 vocal_switch;
    u8 mic_switch;
}effect_data_t;
extern effect_data_t effect_data;

///zyc 2024-12-03
typedef struct _app_rgb_data_t_ {
    u8 rgb_sw;
    u8 rgb_mode;
    u8 r;
    u8 g;
    u8 b;
} app_rgb_data_t; 
extern app_rgb_data_t app_rgb_data;
/***/

//用户自定义数据接收
void rcsp_user_cmd_recieve(void *priv, u8 OpCode, u8 OpCode_SN, u8 *data, u16 len);
//用户自定义数据发送
JL_ERR rcsp_user_cmd_send(u8 *data, u16 len);

void pic_data_rsp_timeout_del(void);
void pic_data_rsp_timeout_cb(void *priv);
void pic_data_recv_ack_deal(void);
void pic_data_recv_nack_deal(void);
#endif // __RCSP_CMD_USER_H__
