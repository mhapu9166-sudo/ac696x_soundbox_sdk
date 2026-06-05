#ifndef __LE_EBIKE_VI_KEY_H__
#define __LE_EBIKE_VI_KEY_H__

#include "app_config.h"
#include "btstack/bluetooth.h"
#include "ble_user.h"

#ifndef TCFG_EBIKE_VI_KEY_ENABLE
#define TCFG_EBIKE_VI_KEY_ENABLE     0
#endif

#if TCFG_EBIKE_VI_KEY_ENABLE

#define EBIKE_VI_KEY_HID_UUID_16     0x1812
#define EBIKE_VI_KEY_HID_LOGO        0xc203

#define ATT_CHARACTERISTIC_2a00_01_VALUE_HANDLE 0x0003
#define ATT_CHARACTERISTIC_ae01_01_VALUE_HANDLE 0x0006
#define ATT_CHARACTERISTIC_ae02_01_VALUE_HANDLE 0x0008
#define ATT_CHARACTERISTIC_ae02_01_CLIENT_CONFIGURATION_HANDLE 0x0009
#define ATT_CHARACTERISTIC_2a05_01_VALUE_HANDLE 0x000c
#define ATT_CHARACTERISTIC_2a05_01_CLIENT_CONFIGURATION_HANDLE 0x000d
#define ATT_CHARACTERISTIC_2a29_01_VALUE_HANDLE 0x0010
#define ATT_CHARACTERISTIC_2a24_01_VALUE_HANDLE 0x0012
#define ATT_CHARACTERISTIC_2a25_01_VALUE_HANDLE 0x0014
#define ATT_CHARACTERISTIC_2a27_01_VALUE_HANDLE 0x0016
#define ATT_CHARACTERISTIC_2a26_01_VALUE_HANDLE 0x0018
#define ATT_CHARACTERISTIC_2a28_01_VALUE_HANDLE 0x001a
#define ATT_CHARACTERISTIC_2a23_01_VALUE_HANDLE 0x001c
#define ATT_CHARACTERISTIC_2a2a_01_VALUE_HANDLE 0x001e
#define ATT_CHARACTERISTIC_2a50_01_VALUE_HANDLE 0x0020
#define ATT_CHARACTERISTIC_2a4e_01_VALUE_HANDLE 0x0023
#define ATT_CHARACTERISTIC_2a4d_01_VALUE_HANDLE 0x0025
#define ATT_CHARACTERISTIC_2a4d_01_CLIENT_CONFIGURATION_HANDLE 0x0026
#define ATT_CHARACTERISTIC_2a4d_02_VALUE_HANDLE 0x0029
#define ATT_CHARACTERISTIC_2a4d_02_CLIENT_CONFIGURATION_HANDLE 0x002a
#define ATT_CHARACTERISTIC_2a4d_03_VALUE_HANDLE 0x002d
#define ATT_CHARACTERISTIC_2a4d_04_VALUE_HANDLE 0x0030
#define ATT_CHARACTERISTIC_2a4d_04_CLIENT_CONFIGURATION_HANDLE 0x0031
#define ATT_CHARACTERISTIC_2a4d_05_VALUE_HANDLE 0x0034
#define ATT_CHARACTERISTIC_2a4d_05_CLIENT_CONFIGURATION_HANDLE 0x0035
#define ATT_CHARACTERISTIC_2a4d_06_VALUE_HANDLE 0x0038
#define ATT_CHARACTERISTIC_2a4d_06_CLIENT_CONFIGURATION_HANDLE 0x0039
#define ATT_CHARACTERISTIC_2a4d_07_VALUE_HANDLE 0x003c
#define ATT_CHARACTERISTIC_2a4d_07_CLIENT_CONFIGURATION_HANDLE 0x003d
#define ATT_CHARACTERISTIC_2a4b_01_VALUE_HANDLE 0x0040
#define ATT_CHARACTERISTIC_2a33_01_VALUE_HANDLE 0x0042
#define ATT_CHARACTERISTIC_2a33_01_CLIENT_CONFIGURATION_HANDLE 0x0043
#define ATT_CHARACTERISTIC_2a4a_01_VALUE_HANDLE 0x0045
#define ATT_CHARACTERISTIC_2a4c_01_VALUE_HANDLE 0x0047

#define TEST_SEND_DATA_RATE          0  //测试上行发送数据
#define TEST_SEND_HANDLE_VAL         ATT_CHARACTERISTIC_ae02_01_VALUE_HANDLE
/* #define TEST_SEND_HANDLE_VAL         ATT_CHARACTERISTIC_ae05_01_VALUE_HANDLE */

typedef int (*ebike_vi_key_send_fn)(u16 handle, u8 *data, u16 len, u8 handle_type);
typedef void (*ebike_vi_key_ble_state_fn)(ble_state_e state);
typedef void (*ebike_vi_key_void_fn)(void);
typedef void (*ebike_vi_key_ae02_ccc_fn)(u8 enable);

u8 *ebike_vi_key_get_profile_data(u16 *len);
void ebike_vi_key_register_send(ebike_vi_key_send_fn send_fn);
void ebike_vi_key_register_smartbox_cb(ebike_vi_key_ble_state_fn set_state,
                                       ebike_vi_key_void_fn check_conn_update,
                                       ebike_vi_key_void_fn can_send_wakeup);
#if TEST_SEND_DATA_RATE
void ebike_vi_key_register_ae02_ccc_test(ebike_vi_key_ae02_ccc_fn fn);
#endif
void ebike_vi_key_on_connect(hci_con_handle_t con_handle);
void ebike_vi_key_on_disconnect(void);
void ebike_vi_key_on_encryption_change(hci_con_handle_t con_handle, u8 status);
void ebike_vi_key_ota_hold_set(u8 hold);
u8 ebike_vi_key_ota_hold_get(void);
int ebike_vi_key_att_read(hci_con_handle_t connection_handle, uint16_t att_handle,
                           uint16_t offset, uint8_t *buffer, uint16_t buffer_size,
                           uint16_t *att_value_len);
int ebike_vi_key_att_write(hci_con_handle_t connection_handle, uint16_t att_handle,
                           uint16_t offset, uint8_t *buffer, uint16_t buffer_size);
int ble_hid_data_send(u8 report_id, u8 *data, u16 len);
void ble_hid_key_deal_test(u16 key_msg);

#endif /* TCFG_EBIKE_VI_KEY_ENABLE */

#endif /* __LE_EBIKE_VI_KEY_H__ */
