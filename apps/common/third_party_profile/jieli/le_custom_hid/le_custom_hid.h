#ifndef __LE_CUSTOM_HID_H
#define __LE_CUSTOM_HID_H

#include <stdint.h>
#include "typedef.h"
#include "app_config.h"

// binary representation
// attribute size in bytes (16), flags(16), handle (16), uuid (16/128), value(...)
//
// gatt profile: HID over GATT(HOGP) + Battery Service + Device Information
//
static const uint8_t profile_data[] = {
    //////////////////////////////////////////////////////
    //
    // 0x0001 PRIMARY_SERVICE  1800 (Generic Access)
    //
    //////////////////////////////////////////////////////
    0x0a, 0x00, 0x02, 0x00, 0x01, 0x00, 0x00, 0x28, 0x00, 0x18,

    /* CHARACTERISTIC,  2a00 (Device Name), READ | DYNAMIC, */
    // 0x0002 CHARACTERISTIC 2a00 READ | DYNAMIC
    0x0d, 0x00, 0x02, 0x00, 0x02, 0x00, 0x03, 0x28, 0x02, 0x03, 0x00, 0x00, 0x2a,
    // 0x0003 VALUE 2a00 READ | DYNAMIC
    0x08, 0x00, 0x02, 0x01, 0x03, 0x00, 0x00, 0x2a,

    /* CHARACTERISTIC,  2a01 (Appearance), READ | DYNAMIC, */
    // 0x0004 CHARACTERISTIC 2a01 READ | DYNAMIC
    0x0d, 0x00, 0x02, 0x00, 0x04, 0x00, 0x03, 0x28, 0x02, 0x05, 0x00, 0x01, 0x2a,
    // 0x0005 VALUE 2a01 READ | DYNAMIC
    0x08, 0x00, 0x02, 0x01, 0x05, 0x00, 0x01, 0x2a,

    //////////////////////////////////////////////////////
    //
    // 0x0006 PRIMARY_SERVICE  1812 (Human Interface Device)
    //
    //////////////////////////////////////////////////////
    0x0a, 0x00, 0x02, 0x00, 0x06, 0x00, 0x00, 0x28, 0x12, 0x18,

    /* CHARACTERISTIC,  2a4e (Protocol Mode), READ | WRITE_WITHOUT_RESPONSE | DYNAMIC, */
    // 0x0007 CHARACTERISTIC 2a4e READ | WRITE_WITHOUT_RESPONSE | DYNAMIC
    0x0d, 0x00, 0x02, 0x00, 0x07, 0x00, 0x03, 0x28, 0x06, 0x08, 0x00, 0x4e, 0x2a,
    // 0x0008 VALUE 2a4e READ | WRITE_WITHOUT_RESPONSE | DYNAMIC
    0x08, 0x00, 0x06, 0x01, 0x08, 0x00, 0x4e, 0x2a,

    /* CHARACTERISTIC,  2a4d (Report: Input, report id 1), READ | NOTIFY | DYNAMIC, */
    // 0x0009 CHARACTERISTIC 2a4d READ | NOTIFY | DYNAMIC
    0x0d, 0x00, 0x02, 0x00, 0x09, 0x00, 0x03, 0x28, 0x12, 0x0a, 0x00, 0x4d, 0x2a,
    // 0x000a VALUE 2a4d READ | NOTIFY | DYNAMIC
    0x08, 0x00, 0x12, 0x01, 0x0a, 0x00, 0x4d, 0x2a,
    // 0x000b CLIENT_CHARACTERISTIC_CONFIGURATION
    0x0a, 0x00, 0x0a, 0x01, 0x0b, 0x00, 0x02, 0x29, 0x00, 0x00,
    // 0x000c REPORT_REFERENCE, READ, report id 1, report type: Input(1)
    0x0a, 0x00, 0x02, 0x00, 0x0c, 0x00, 0x08, 0x29, 0x01, 0x01,

    /* CHARACTERISTIC,  2a4b (Report Map), READ | DYNAMIC, */
    // 0x000d CHARACTERISTIC 2a4b READ | DYNAMIC
    0x0d, 0x00, 0x02, 0x00, 0x0d, 0x00, 0x03, 0x28, 0x02, 0x0e, 0x00, 0x4b, 0x2a,
    // 0x000e VALUE 2a4b READ | DYNAMIC
    0x08, 0x00, 0x02, 0x01, 0x0e, 0x00, 0x4b, 0x2a,

    /* CHARACTERISTIC,  2a4a (HID Information), READ, */
    // 0x000f CHARACTERISTIC 2a4a READ
    0x0d, 0x00, 0x02, 0x00, 0x0f, 0x00, 0x03, 0x28, 0x02, 0x10, 0x00, 0x4a, 0x2a,
    // 0x0010 VALUE 2a4a READ: bcdHID = 0x0111, bCountryCode = 0x00, Flags = 0x03(RemoteWake | NormallyConnectable)
    0x0c, 0x00, 0x02, 0x00, 0x10, 0x00, 0x4a, 0x2a, 0x11, 0x01, 0x00, 0x03,

    /* CHARACTERISTIC,  2a4c (HID Control Point), WRITE_WITHOUT_RESPONSE | DYNAMIC, */
    // 0x0011 CHARACTERISTIC 2a4c WRITE_WITHOUT_RESPONSE | DYNAMIC
    0x0d, 0x00, 0x02, 0x00, 0x11, 0x00, 0x03, 0x28, 0x04, 0x12, 0x00, 0x4c, 0x2a,
    // 0x0012 VALUE 2a4c WRITE_WITHOUT_RESPONSE | DYNAMIC
    0x08, 0x00, 0x04, 0x01, 0x12, 0x00, 0x4c, 0x2a,

    //////////////////////////////////////////////////////
    //
    // 0x0013 PRIMARY_SERVICE  180f (Battery Service)
    //
    //////////////////////////////////////////////////////
    0x0a, 0x00, 0x02, 0x00, 0x13, 0x00, 0x00, 0x28, 0x0f, 0x18,

    /* CHARACTERISTIC,  2a19 (Battery Level), READ | NOTIFY | DYNAMIC, */
    // 0x0014 CHARACTERISTIC 2a19 READ | NOTIFY | DYNAMIC
    0x0d, 0x00, 0x02, 0x00, 0x14, 0x00, 0x03, 0x28, 0x12, 0x15, 0x00, 0x19, 0x2a,
    // 0x0015 VALUE 2a19 READ | NOTIFY | DYNAMIC
    0x08, 0x00, 0x12, 0x01, 0x15, 0x00, 0x19, 0x2a,
    // 0x0016 CLIENT_CHARACTERISTIC_CONFIGURATION
    0x0a, 0x00, 0x0a, 0x01, 0x16, 0x00, 0x02, 0x29, 0x00, 0x00,

    //////////////////////////////////////////////////////
    //
    // 0x0017 PRIMARY_SERVICE  180a (Device Information)
    //
    //////////////////////////////////////////////////////
    0x0a, 0x00, 0x02, 0x00, 0x17, 0x00, 0x00, 0x28, 0x0a, 0x18,

    /* CHARACTERISTIC,  2a50 (PnP ID), READ, */
    // 0x0018 CHARACTERISTIC 2a50 READ
    0x0d, 0x00, 0x02, 0x00, 0x18, 0x00, 0x03, 0x28, 0x02, 0x19, 0x00, 0x50, 0x2a,
    // 0x0019 VALUE 2a50 READ: Vendor ID Source = 0x02(USB), VID = 0x05d6(JieLi), PID = 0x0001, Version = 0x0001
    0x0f, 0x00, 0x02, 0x00, 0x19, 0x00, 0x50, 0x2a, 0x02, 0xd6, 0x05, 0x01, 0x00, 0x01, 0x00,

    // END
    0x00, 0x00,
};

//
// characteristics <--> handles
//
#define ATT_CHARACTERISTIC_2a00_01_VALUE_HANDLE                    0x0003
#define ATT_CHARACTERISTIC_2a01_01_VALUE_HANDLE                    0x0005
#define ATT_CHARACTERISTIC_2a4e_01_VALUE_HANDLE                    0x0008
#define ATT_CHARACTERISTIC_2a4d_01_VALUE_HANDLE                    0x000a
#define ATT_CHARACTERISTIC_2a4d_01_CLIENT_CONFIGURATION_HANDLE     0x000b
#define ATT_CHARACTERISTIC_2a4d_01_REPORT_REFERENCE_HANDLE         0x000c
#define ATT_CHARACTERISTIC_2a4b_01_VALUE_HANDLE                    0x000e
#define ATT_CHARACTERISTIC_2a4a_01_VALUE_HANDLE                    0x0010
#define ATT_CHARACTERISTIC_2a4c_01_VALUE_HANDLE                    0x0012
#define ATT_CHARACTERISTIC_2a19_01_VALUE_HANDLE                    0x0015
#define ATT_CHARACTERISTIC_2a19_01_CLIENT_CONFIGURATION_HANDLE     0x0016
#define ATT_CHARACTERISTIC_2a50_01_VALUE_HANDLE                    0x0019

//-------------------------------------------------------------------
// 音乐控制按键值, 与报告描述符(hid_report_map)的 Input 位序一一对应
//-------------------------------------------------------------------
#define HID_MUSIC_KEY_PLAY_PAUSE      BIT(0)  //播放/暂停
#define HID_MUSIC_KEY_NEXT_TRACK      BIT(1)  //下一曲
#define HID_MUSIC_KEY_PREV_TRACK      BIT(2)  //上一曲
#define HID_MUSIC_KEY_STOP            BIT(3)  //停止
#define HID_MUSIC_KEY_MUTE            BIT(4)  //静音
#define HID_MUSIC_KEY_VOL_UP          BIT(5)  //音量+
#define HID_MUSIC_KEY_VOL_DOWN        BIT(6)  //音量-

//-------------------------------------------------------------------
// 对外接口
//-------------------------------------------------------------------
//发送音乐控制键(自动补发按键释放), key 取值为上面 HID_MUSIC_KEY_xxx
int le_hid_music_key_click(u8 key);
//发送原始 report 值(不自动释放), 按下后需要再发 0 释放
int le_hid_music_key_send(u8 key);

#endif
