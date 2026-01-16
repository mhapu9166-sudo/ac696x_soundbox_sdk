/**
 * @file tuya_ble_port.c
 * @brief This is tuya_ble_port file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "le/ble_api.h"
#include "le/le_user.h"
#include "system/timer.h"
#include "user_cfg.h"
#include "sdfile.h"
#include "fs/fs.h"

// #include "string.h"
//tkl
#include "tkl_thread.h"
#include "tkl_queue.h"
//tal system
#include "tal_sleep.h"
#include "tal_ota.h"
#include "tal_system.h"
#include "tal_log.h"
#include "tal_sw_timer.h"
//tal driver
#include "tal_rtc.h"
#include "tal_utc.h"
#include "tal_uart.h"
#include "tal_flash.h"
#include "tal_adc.h"
#include "tal_gpio.h"
#include "tal_pwm.h"
#include "tal_spi.h"
#include "tal_i2c.h"
#include "tal_watchdog.h"
//tal bluetooth
#include "tal_bluetooth.h"

#if !defined(ENABLE_PLATFORM_USE_LIGHTWEIGHT_AES_COMPONENT) || (ENABLE_PLATFORM_USE_LIGHTWEIGHT_AES_COMPONENT == 0)
#include "tal_ble_aes.h"
#include "tal_ble_md5.h"
#else
#include "tal_ble_lightweight_aes.h"
#include "tal_ble_lightweight_md5.h"
#endif
#include "tuya_ble_config.h"
#include "tuya_ble_port.h"

#include "tuya_ble_internal_config.h"


#include "tuya_ble_log.h"

#define TUYA_BLE_LOG_ENABLE_USER 1
#if TUYA_BLE_LOG_ENABLE_USER
#define TUYA_BLE_LOG_USER_PRINT printf
#elif
#define TUYA_BLE_LOG_USER_PRINT 
#endif


/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TY_TIMER_MAX_NUM  20

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct {
    TIMER_ID timer_id;
    UINT8_T  is_occupy;
    UINT32_T ms;
    tuya_ble_timer_mode mode;
    tuya_ble_timer_handler_t timeout_handler;
} ty_timer_item_t;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC ty_timer_item_t ty_timer_pool[TY_TIMER_MAX_NUM] = {0};
#if (defined(ENABLE_PLATFORM_USE_LIGHTWEIGHT_AES_COMPONENT) && (ENABLE_PLATFORM_USE_LIGHTWEIGHT_AES_COMPONENT == 1))
__attribute__((aligned(4))) STATIC UINT8_T sg_input_buffer[640];
#endif

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

enum {
    BLE_TASK_MSG_MSG_COMES,
    BLE_TASK_MSG_INFO_SYNC_AUTH,
    BLE_TASK_MSG_INFO_SYNC_SYS,
};

struct ble_task_param {
    char *ble_task_name;
    OS_SEM ble_sem;
};

//涂鸦会调我们的接口开task，这个结构体用来保存一下信息
struct ble_task_param ble_task = {
    .ble_task_name = NULL,
};


void tuya_set_adv_enable();
tuya_ble_status_t tuya_ble_gap_advertising_adv_data_update(UINT8_T CONST* p_ad_data, UINT8_T ad_len)
{
    u8 ret = 0;
    ble_op_adv_enable(0);
    ble_op_set_adv_data((int)ad_len, (void *)p_ad_data);
    tuya_set_adv_enable();
    printf("%s %d\n", __func__, __LINE__);
    put_buf((uint8_t *)p_ad_data, ad_len);
    return TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_gap_advertising_scan_rsp_data_update(UINT8_T CONST* p_sr_data, UINT8_T sr_len)
{
    u8 ret = 0;
    ble_op_adv_enable(0);
    ble_op_set_rsp_data((int)sr_len, (void *)p_sr_data);
    printf("%s %d\n", __func__, __LINE__);
    put_buf((uint8_t *)p_sr_data, sr_len);
    tuya_set_adv_enable();
    return TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_gap_disconnect(VOID_T)
{
    struct ble_server_operation_t *ble_operation = NULL;
    ble_get_server_operation_table(&ble_operation);
    if (ble_operation && ble_operation->disconnect) {
        ble_operation->disconnect(NULL);
        return TUYA_BLE_SUCCESS;
    }

    return TUYA_BLE_ERR_INVALID_STATE;
}

tuya_ble_status_t tuya_ble_gap_addr_get(tuya_ble_gap_addr_t* p_addr)
{
    u8 ret;
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    if (p_addr->addr_type == TUYA_BLE_ADDRESS_TYPE_PUBLIC) {
        ret = le_controller_get_mac(p_addr->addr);
    } else if (p_addr->addr_type == TUYA_BLE_ADDRESS_TYPE_RANDOM) {
        ret = le_controller_get_random_mac(p_addr->addr);
    }
    return ret ? TUYA_BLE_ERR_NOT_FOUND : TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_gap_addr_set(tuya_ble_gap_addr_t* p_addr)
{
    u8 ret;
    ble_op_adv_enable(0);
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    TUYA_BLE_LOG_USER_PRINT("tuya_ble_gap_addr_set=%d\n", p_addr->addr_type);
    TUYA_BLE_LOG_HEXDUMP_DEBUG("addr", p_addr->addr, 6);
    ble_op_set_own_address_type(p_addr->addr_type);
    if (p_addr->addr_type == TUYA_BLE_ADDRESS_TYPE_PUBLIC) {
        ret = le_controller_set_mac(p_addr->addr);
    } else if (p_addr->addr_type == TUYA_BLE_ADDRESS_TYPE_RANDOM) {
        ret = le_controller_set_random_mac(p_addr->addr);
    }
    ble_op_adv_enable(1);
    return ret ? TUYA_BLE_ERR_INVALID_ADDR : TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_gatt_send_data(CONST UINT8_T* p_data, UINT16_T len)
{
   int ret = 0;
    struct ble_server_operation_t *ble_operation = NULL;
    // TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    ble_get_server_operation_table(&ble_operation);
    if (ble_operation && ble_operation->send_data) {
        ret = ble_operation->send_data(NULL, p_data, len);
        // TUYA_BLE_LOG_USER_PRINT("%d\n", ret);
        return ret ? TUYA_BLE_ERR_UNKNOWN : TUYA_BLE_SUCCESS;
    }
    return TUYA_BLE_ERR_INVALID_STATE;
}

TUYA_WEAK_ATTRIBUTE tuya_ble_status_t tuya_ble_device_info_characteristic_value_update(UINT8_T CONST *p_data, UINT8_T data_len)
{
    TAL_BLE_DATA_T data = {0};
    data.len = data_len;
    data.p_data = (VOID_T*)p_data;
    tal_ble_server_common_read_update(&data);
    return TUYA_BLE_SUCCESS;
}

TUYA_WEAK_ATTRIBUTE tuya_ble_status_t tuya_ble_long_range_ext_adv_data_update(UINT8_T CONST *p_data, UINT8_T data_len)
{
    return TUYA_BLE_SUCCESS;
}

TUYA_WEAK_ATTRIBUTE tuya_ble_status_t tuya_ble_link_security_request(void)
{
    return TUYA_BLE_ERR_COMMON;
}

tuya_ble_status_t tuya_ble_common_uart_init(VOID_T)
{
    return TUYA_BLE_ERR_COMMON;
}

tuya_ble_status_t tuya_ble_common_uart_send_data(CONST UINT8_T* p_data, UINT16_T len)
{
    return tal_uart_write(0, (VOID_T*)p_data, len);
}


struct timer_param {
    tuya_ble_timer_mode mode;
    tuya_ble_timer_handler_t timeout_handler;
    uint32_t timeout_value_ms;
};

static struct timer_param ble_timer;

tuya_ble_status_t tuya_ble_timer_create(VOID_T** p_timer_id, UINT32_T timeout_value_ms, tuya_ble_timer_mode mode, tuya_ble_timer_handler_t timeout_handler)
{
    *p_timer_id = malloc(2);
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    if (*p_timer_id) {
        //我们的timer不需要create，所以这里只需要保存一下信息
        *(u16 *)(*p_timer_id) = 0;
        ble_timer.mode = mode;
        ble_timer.timeout_handler = timeout_handler;
        ble_timer.timeout_value_ms = timeout_value_ms;
        return TUYA_BLE_SUCCESS;
    }

    return TUYA_BLE_ERR_NO_MEM;
}

tuya_ble_status_t tuya_ble_timer_delete(VOID_T* timer_id)
{
    u16 id = *(u16 *)timer_id;
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    if (id) {
        if (ble_timer.mode == TUYA_BLE_TIMER_SINGLE_SHOT) {
            sys_timeout_del(id);
        } else {
            sys_timer_del(id);
        }
    }
    free(timer_id);
    return TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_timer_start(VOID_T* timer_id)
{
    u16 id = *(u16 *)timer_id;
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    if (id) {
        if (ble_timer.mode == TUYA_BLE_TIMER_SINGLE_SHOT) {
            sys_timeout_del(id);
        } else {
            sys_timer_del(id);
        }
    }
    u16(*sys_timer_create)(void *priv, void (*func)(void *priv), u32 msec);
    sys_timer_create = (ble_timer.mode == TUYA_BLE_TIMER_SINGLE_SHOT) ? sys_timeout_add : sys_timer_add;
    *(u16 *)timer_id = sys_timer_create(NULL, ble_timer.timeout_handler, ble_timer.timeout_value_ms);
    return TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_timer_restart(VOID_T* timer_id, UINT32_T timeout_value_ms)
{
    u16 id = *(u16 *)timer_id;
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    sys_timer_modify(id, timeout_value_ms);
    sys_timer_re_run(id);
    return TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_timer_stop(VOID_T* timer_id)
{
    return TUYA_BLE_SUCCESS;
}

VOID_T tuya_ble_device_delay_ms(UINT32_T ms)
{
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    if (ms < 10) {
        ms = 10;
    }
    os_time_dly(ms / 10);
}

VOID_T tuya_ble_device_delay_us(UINT32_T us)
{
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    delay_us(us);
}

tuya_ble_status_t tuya_ble_rand_generator(UINT8_T* p_buf, UINT8_T len)
{
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    get_random_number(p_buf, len);
    return TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_device_reset(VOID_T)
{
    tal_system_reset();
    return TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_rtc_get_timestamp(UINT32_T* timestamp, INT32_T* timezone)
{
    tal_rtc_time_get(timestamp);
    *timezone = tal_utc_get_time_zone();
    return TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_rtc_set_timestamp(UINT32_T timestamp, INT32_T timezone)
{
    tal_rtc_time_set(timestamp);
    tal_utc_set_time_zone(timezone);
    return TUYA_BLE_SUCCESS;
}

typedef enum _FLASH_ERASER {
    CHIP_ERASER,
    BLOCK_ERASER,//4k
    SECTOR_ERASER,//64k
} FLASH_ERASER;


//
extern bool sfc_erase(FLASH_ERASER cmd, u32 addr);
extern u32 sdfile_cpu_addr2flash_addr(u32 offset);

#define USER_FILE_NAME       SDFILE_APP_ROOT_PATH"USERIF"
#define NV_MODE_FILE         0 //固定放在一个指定的区域，一般情况下不会被意外擦除，flash比较大的方案建议用这个
#define NV_MODE_VM           1 //用VM存，被意外擦除的概率比较高，比如升级的时候，flash空间不够的时候用这个
#define TUYA_BLE_NV_MODE     NV_MODE_FILE
//使用文件的的方式保存数据，需要在ini文件添加下面的配置
/*
USERIF_ADR=AUTO;
USERIF_LEN=0x4000;
USERIF_OPT=1;
*/
FILE *code_fp = NULL;

struct vfs_attr code_attr = {0};
struct vfs_attr attr;

typedef struct __tuya_addr_to_vfs {
    u32 tuya_start_addr;//0
    u32 vfs_satrt_addr;//1
} tuya_addr_to_vfs;

static tuya_addr_to_vfs addr_sw;

tuya_ble_status_t tuya_ble_nv_init(VOID_T)
{
#if (TUYA_BLE_NV_MODE == NV_MODE_FILE)
    if (code_fp) {
        return TUYA_BLE_SUCCESS;
    }
    code_fp = fopen(USER_FILE_NAME, "r+w");
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    if (code_fp == NULL) {
        TUYA_BLE_LOG_USER_PRINT("file open err!!!");
        return TUYA_BLE_ERR_RESOURCES;
    }
    printf(">>>>init code_fp:0x%x",code_fp);
    fget_attrs(code_fp, &attr);
    if (attr.fsize < 2048) {
        TUYA_BLE_LOG_USER_PRINT("file size err!!!");
    }
    addr_sw.tuya_start_addr = 0;
    addr_sw.vfs_satrt_addr = attr.sclust;
    TUYA_BLE_LOG_USER_PRINT("addr %x,%x\n", attr.sclust, addr_sw.tuya_start_addr);
    TUYA_BLE_LOG_USER_PRINT("tuya_ble_nv_initok\n");
#endif

    return TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_nv_erase(UINT32_T addr, UINT32_T size)
{
#if (TUYA_BLE_NV_MODE == NV_MODE_FILE)
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    if (code_fp == NULL) {
        TUYA_BLE_LOG_USER_PRINT("file ptr err!!!");
        return TUYA_BLE_ERR_RESOURCES;
    }
    u32 flash_addr = sdfile_cpu_addr2flash_addr(addr_sw.vfs_satrt_addr + addr);
    sfc_erase(SECTOR_ERASER, flash_addr);// 4k
#endif
    return TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_nv_write(UINT32_T addr, CONST UINT8_T* p_data, UINT32_T size)
{
#if (TUYA_BLE_NV_MODE == NV_MODE_FILE)
    FILE *write_fp = code_fp;
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    if (code_fp == NULL) {
        TUYA_BLE_LOG_USER_PRINT("file ptr err!!!");
        return TUYA_BLE_ERR_RESOURCES;
    }
    int ret = 0;
    ret = fseek(write_fp, addr, SEEK_SET);
    TUYA_BLE_LOG_USER_PRINT("code_fp=%xfseek=%x,addr_star=%d,size=%d\n", code_fp,addr, ret, size);
    int r = fwrite(write_fp, p_data, size);//更新数据到自定义区，写数据前需要擦除，确保处于FF状态才能成功写入
    if (r != size) {
        TUYA_BLE_LOG_USER_PRINT("write file error code %x", r);
    }
#else
    u8 index;
    switch (addr) {
    case TUYA_BLE_AUTH_FLASH_ADDR:
        index = CFG_USER_TUYA_INFO_AUTH;
        break;
    case TUYA_BLE_AUTH_FLASH_BACKUP_ADDR:
        index = CFG_USER_TUYA_INFO_AUTH_BK;
        break;
    case TUYA_BLE_SYS_FLASH_ADDR:
        index = CFG_USER_TUYA_INFO_SYS;
        break;
    case TUYA_BLE_SYS_FLASH_BACKUP_ADDR:
        index = CFG_USER_TUYA_INFO_SYS_BK;
        break;

    default:
        return TUYA_BLE_ERR_INVALID_ADDR;
    }
    if (syscfg_write(index, p_data, size) != size) {
        return TUYA_BLE_ERR_INVALID_ADDR;
    }
#endif
    //发消息，用来给TWS同步app配对数据
    if (addr == TUYA_BLE_AUTH_FLASH_ADDR) {
        if (ble_task.ble_task_name) {
            os_taskq_post_msg(ble_task.ble_task_name, 1, BLE_TASK_MSG_INFO_SYNC_AUTH);
        }
    } else if (addr == TUYA_BLE_SYS_FLASH_ADDR) {
        if (ble_task.ble_task_name) {
            os_taskq_post_msg(ble_task.ble_task_name, 1, BLE_TASK_MSG_INFO_SYNC_SYS);
        }
    }
    return TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_nv_read(UINT32_T addr, UINT8_T* p_data, UINT32_T size)
{
#if (TUYA_BLE_NV_MODE == NV_MODE_FILE)
    FILE *read_fp = code_fp;
    TUYA_BLE_LOG_USER_PRINT("%s  0x%x\n", __func__,addr);
    if (code_fp == NULL) {
        TUYA_BLE_LOG_USER_PRINT("file ptr err!!!");
        return TUYA_BLE_ERR_RESOURCES;
    }
    fseek(read_fp, addr, SEEK_SET);
    fread(read_fp, p_data, size);//文件模式读取自定义数据区
    TUYA_BLE_LOG_HEXDUMP_DEBUG("file read:", p_data, size);
#else
    u8 index;
    switch (addr) {
    case TUYA_BLE_AUTH_FLASH_ADDR:
        index = CFG_USER_TUYA_INFO_AUTH;
        break;
    case TUYA_BLE_AUTH_FLASH_BACKUP_ADDR:
        index = CFG_USER_TUYA_INFO_AUTH_BK;
        break;
    case TUYA_BLE_SYS_FLASH_ADDR:
        index = CFG_USER_TUYA_INFO_SYS;
        break;
    case TUYA_BLE_SYS_FLASH_BACKUP_ADDR:
        index = CFG_USER_TUYA_INFO_SYS_BK;
        break;

    default:
        return TUYA_BLE_ERR_INVALID_ADDR;
    }
    syscfg_read(index, p_data, size);
#endif
    return TUYA_BLE_SUCCESS;
}

#if TUYA_BLE_USE_OS

BOOL_T tuya_ble_os_task_create(VOID_T** pp_handle, CONST char *p_name, VOID_T (*p_routine)(VOID_T *), VOID_T* p_param, UINT16_T stack_size, UINT16_T priority)
{
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    int ret = os_task_create(p_routine, p_param, priority, stack_size, 256, p_name);
    if (ret == 0) {
        ble_task.ble_task_name = p_name;
        os_sem_create(&ble_task.ble_sem, 0);
        TUYA_BLE_LOG_USER_PRINT("%s succ\n", __func__);
    }
    return ret ? false : true;
}

BOOL_T tuya_ble_os_task_delete(VOID_T* p_handle)
{
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    if (ble_task.ble_task_name) {
        os_task_del(ble_task.ble_task_name);
        os_sem_del(&ble_task.ble_sem, 0);
        ble_task.ble_task_name = NULL;
    }
    return true;
}

BOOL_T tuya_ble_os_task_suspend(VOID_T* p_handle)
{
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    if (ble_task.ble_task_name) {
        os_sem_pend(&ble_task.ble_sem, 0);
    }
    return true;
}

BOOL_T tuya_ble_os_task_resume(VOID_T* p_handle)
{
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    if (ble_task.ble_task_name) {
        os_sem_set(&ble_task.ble_sem, 1);
        os_sem_post(&ble_task.ble_sem);
    }
    return true;
}
#include "circular_buf.h"
struct ble_msg_queue {
    cbuffer_t queue_hdl;
    u8 *queue;
    u8 enable;
    u32 msg_size;
};

struct ble_msg_queue ble_queue;


BOOL_T tuya_ble_os_msg_queue_create(VOID_T **pp_handle, UINT32_T msg_num, UINT32_T msg_size)
{
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    memset(&ble_queue, 0x00, sizeof(ble_queue));
    ble_queue.queue = malloc(msg_size * msg_num);
    if (ble_queue.queue) {
        *pp_handle = (void *)ble_queue.queue;
        ble_queue.msg_size = msg_size;
        cbuf_init(&ble_queue.queue_hdl, ble_queue.queue, msg_size * msg_num);
        ble_queue.enable = 1;
        return true;
    }
    return false;
}

BOOL_T tuya_ble_os_msg_queue_delete(VOID_T* p_handle)
{
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    if (ble_queue.enable) {
        ble_queue.enable = 0;
        free(ble_queue.queue);
        ble_queue.queue = NULL;
    }
    return true;
}

BOOL_T tuya_ble_os_msg_queue_peek(VOID_T* p_handle, UINT32_T *p_msg_num)
{
    return false;
}

void (*tuya_cb_handler)(tuya_ble_cb_evt_param_t *event) = NULL;
void tuya_event_to_earphone(u8 msg, u8 sub_msg, u32 value);

BOOL_T tuya_ble_os_msg_queue_send(VOID_T* p_handle, VOID_T* p_msg, UINT32_T wait_ms)
{
    printf("%s %d\n", __func__, ble_queue.enable);
    if (ble_queue.enable) {
        TUYA_BLE_LOG_USER_PRINT("%s %d\n", __func__, __LINE__);
        int wlen = cbuf_write(&ble_queue.queue_hdl, p_msg, ble_queue.msg_size);
        os_taskq_post_msg(ble_task.ble_task_name, 2, BLE_TASK_MSG_MSG_COMES, (u32)p_handle);
    }
    return true;
}

static bool tuya_ble_os_msg_queue_recv_sub_deal(void *p_msg)
{
    tuya_ble_evt_param_t *evt = (tuya_ble_evt_param_t *)p_msg;
    TUYA_BLE_LOG_DEBUG("%s\n", __func__);
    bool ret = false;
    switch (evt->hdr.event) {
    case TUYA_BLE_EVT_DATA_PASSTHROUGH:
        break;

    default:
        return true;
    }

    return ret;
}
BOOL_T tuya_ble_os_msg_queue_recv(VOID_T* p_handle, VOID_T* p_msg, UINT32_T wait_ms)
{
    int ret;
    int msg[16];
    ret = os_task_pend("taskq", msg, ARRAY_SIZE(msg));
    if (ret != OS_TASKQ) {
        return false;
    }
    if (msg[0] != Q_MSG) {
        return false;
    }

    TUYA_BLE_LOG_USER_PRINT("tuya_ble_os_msg_queue_recv\n");

    bool b_ret = false;

    switch (msg[1]) {
    case BLE_TASK_MSG_MSG_COMES:
        cbuf_read(&ble_queue.queue_hdl, p_msg, ble_queue.msg_size);
        if ((u32)msg[2] == (u32)ble_queue.queue) {
            b_ret = tuya_ble_os_msg_queue_recv_sub_deal(p_msg);
        } else {
            tuya_cb_handler = (void(*)(tuya_ble_cb_evt_param_t *))msg[2];
            tuya_cb_handler((tuya_ble_cb_evt_param_t *)p_msg);
        }
        break;

    case BLE_TASK_MSG_INFO_SYNC_AUTH:
        //设备信息变更（比如mac变更，但是正常使用不会跑这里）要同步tws
        // tuya_event_to_earphone(TUYA_BLE_TO_EARPHONE_SYNC_AUTH_MSG, 0, 0);
        break;

    case BLE_TASK_MSG_INFO_SYNC_SYS:
        //app配对信息变更要同步tws
        //tuya_event_to_earphone(TUYA_BLE_TO_EARPHONE_SYNC_SYS_MSG, 0, 0);
        break;

    default:
        break;
    }

    //TUYA_BLE_LOG_USER_PRINT("deal ret %d\n", b_ret);

    return b_ret;
}

BOOL_T tuya_ble_event_queue_send_port(tuya_ble_evt_param_t *evt, UINT32_T wait_ms)
{
    TUYA_BLE_LOG_USER_PRINT("%s\n", __func__);
    return tuya_ble_os_msg_queue_send((void *)ble_queue.queue, evt, wait_ms);
}

#endif

TUYA_WEAK_ATTRIBUTE BOOL_T tuya_ble_aes128_ecb_encrypt(UINT8_T* key, UINT8_T* input, UINT16_T input_len, UINT8_T* output)
{
#if !defined(ENABLE_PLATFORM_USE_LIGHTWEIGHT_AES_COMPONENT) || (ENABLE_PLATFORM_USE_LIGHTWEIGHT_AES_COMPONENT == 0)
    UINT16_T length;
    mbedtls_aes_context aes_ctx;
    //
    if (input_len%16) {
        return FALSE;
    }

    length = input_len;

    mbedtls_aes_init(&aes_ctx);

    mbedtls_aes_setkey_enc(&aes_ctx, key, 128);

    while (length > 0) {
        mbedtls_aes_crypt_ecb(&aes_ctx, MBEDTLS_AES_ENCRYPT, input, output);
        input  += 16;
        output += 16;
        length -= 16;
    }

    mbedtls_aes_free(&aes_ctx);

    return TRUE;
#else
    uint16_t length, i;
    uint8_t *input_buffer_ptr = sg_input_buffer;
    //
    if (input_len%16) {
        return false;
    }

    length = input_len;
    memcpy(input_buffer_ptr, input, input_len);

    for (i = 0; i < length; i += 16) {
        AES128_ECB_encrypt(input_buffer_ptr, key,output);
        input_buffer_ptr += 16;
        output += 16;
    }

    return true;
#endif
}

TUYA_WEAK_ATTRIBUTE BOOL_T tuya_ble_aes128_ecb_decrypt(UINT8_T* key, UINT8_T* input, UINT16_T input_len, UINT8_T* output)
{
#if !defined(ENABLE_PLATFORM_USE_LIGHTWEIGHT_AES_COMPONENT) || (ENABLE_PLATFORM_USE_LIGHTWEIGHT_AES_COMPONENT == 0)
    UINT16_T length;
    mbedtls_aes_context aes_ctx;

    if (input_len%16) {
        return FALSE;
    }

    length = input_len;

    mbedtls_aes_init(&aes_ctx);
    mbedtls_aes_setkey_dec(&aes_ctx, key, 128);

    while (length > 0) {
        mbedtls_aes_crypt_ecb(&aes_ctx, MBEDTLS_AES_DECRYPT, input, output);
        input  += 16;
        output += 16;
        length -= 16;
    }

    mbedtls_aes_free(&aes_ctx);

    return TRUE;
#else
    uint16_t length, i;
    uint8_t *input_buffer_ptr = sg_input_buffer;
    //
    if (input_len%16) {
        return false;
    }

    length = input_len;
    memcpy(input_buffer_ptr, input, input_len);

    for (i = 0; i < length; i += 16) {
        AES128_ECB_decrypt(input_buffer_ptr, key,output);
        input_buffer_ptr += 16;
        output += 16;
    }

    return true;
#endif
}

TUYA_WEAK_ATTRIBUTE BOOL_T tuya_ble_aes128_cbc_encrypt(UINT8_T* key, UINT8_T* iv, UINT8_T* input, UINT16_T input_len, UINT8_T* output)
{
#if !defined(ENABLE_PLATFORM_USE_LIGHTWEIGHT_AES_COMPONENT) || (ENABLE_PLATFORM_USE_LIGHTWEIGHT_AES_COMPONENT == 0)
    mbedtls_aes_context aes_ctx;

    if (input_len%16) {
        return FALSE;
    }

    mbedtls_aes_init(&aes_ctx);
    mbedtls_aes_setkey_enc(&aes_ctx, key, 128);
    mbedtls_aes_crypt_cbc(&aes_ctx, MBEDTLS_AES_ENCRYPT, input_len, iv, input, output);
    mbedtls_aes_free(&aes_ctx);

    return TRUE;
#else
    if (input_len%16) {
        return false;
    }

    memcpy(sg_input_buffer, input, input_len);

    AES128_CBC_encrypt_buffer(output, sg_input_buffer, input_len, key, iv);

    return true;
#endif
}

TUYA_WEAK_ATTRIBUTE BOOL_T tuya_ble_aes128_cbc_decrypt(UINT8_T *key, UINT8_T *iv, UINT8_T *input, UINT16_T input_len, UINT8_T *output)
{
#if !defined(ENABLE_PLATFORM_USE_LIGHTWEIGHT_AES_COMPONENT) || (ENABLE_PLATFORM_USE_LIGHTWEIGHT_AES_COMPONENT == 0)
    mbedtls_aes_context aes_ctx;

    if (input_len%16) {
        return FALSE;
    }

    mbedtls_aes_init(&aes_ctx);
    mbedtls_aes_setkey_dec(&aes_ctx, key, 128);
    mbedtls_aes_crypt_cbc(&aes_ctx, MBEDTLS_AES_DECRYPT, input_len, iv, input, output);
    mbedtls_aes_free(&aes_ctx);

    return TRUE;
#else
    if (input_len%16) {
        return false;
    }

    memcpy(sg_input_buffer, input, input_len);
    AES128_CBC_decrypt_buffer(output, sg_input_buffer, input_len, key, iv);

    return true;
#endif
}

TUYA_WEAK_ATTRIBUTE BOOL_T tuya_ble_md5_crypt(UINT8_T *input, UINT16_T input_len, UINT8_T *output)
{
    mbedtls_md5_context md5_ctx;
    mbedtls_md5_init(&md5_ctx);
    mbedtls_md5_starts(&md5_ctx);
    mbedtls_md5_update(&md5_ctx, input, input_len);
    mbedtls_md5_finish(&md5_ctx, output);
    mbedtls_md5_free(&md5_ctx);

    return TRUE;
}

TUYA_WEAK_ATTRIBUTE BOOL_T tuya_ble_md5_crypt_loop(mbedtls_md5_context *ctx, ENUM_MD5_CRYPE_LOOP_STEP step, UINT8_T *input, UINT16_T input_len, UINT8_T *output)
{
    int ret = -1;

    if (MD5_CRYPT_LOOP_STEP_INIT == step) {
        mbedtls_md5_init(ctx);
        ret = mbedtls_md5_starts_ret(ctx);
    } else if (MD5_CRYPT_LOOP_STEP_UPDATE == step) {
        ret = mbedtls_md5_update_ret(ctx, input, input_len);
    } else if (MD5_CRYPT_LOOP_STEP_FINISH == step) {
        ret = mbedtls_md5_finish_ret(ctx, output);
    }

    if (ret != 0) {
        mbedtls_md5_free(ctx);
    }

    return (ret == 0) ? TRUE : FALSE;
}

BOOL_T tuya_ble_sha256_crypt(CONST UINT8_T* input, UINT16_T input_len, UINT8_T* output)
{
    return FALSE;
}

VOID_T* tuya_ble_port_malloc(UINT32_T size)
{
    return NULL;
}

VOID_T tuya_ble_port_free(VOID_T* pv)
{
    return;
}

TUYA_WEAK_ATTRIBUTE BOOL_T tuya_ble_hmac_sha1_crypt(CONST UINT8_T *key, UINT32_T key_len, CONST UINT8_T *input, UINT32_T input_len, UINT8_T *output)
{
    return FALSE;
}

TUYA_WEAK_ATTRIBUTE BOOL_T tuya_ble_hmac_sha256_crypt(CONST UINT8_T *key, UINT32_T key_len, CONST UINT8_T *input, UINT32_T input_len, UINT8_T *output)
{
    return FALSE;
}

TUYA_WEAK_ATTRIBUTE tuya_ble_status_t tuya_ble_ecc_verify_secp256r1(CONST UINT8_T* p_pk, CONST UINT8_T* p_hash, UINT32_T hash_size, CONST UINT8_T* p_sig)
{
    return TUYA_BLE_ERR_COMMON;
}

TUYA_WEAK_ATTRIBUTE tuya_ble_status_t tuya_ble_ecc_sign_secp256r1(CONST UINT8_T* p_sk, CONST UINT8_T* p_data, UINT32_T data_size, UINT8_T* p_sig)
{
    return TUYA_BLE_ERR_COMMON;
}

