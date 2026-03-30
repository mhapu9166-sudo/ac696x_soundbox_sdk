#include "cpu.h"
#include "asm/br25.h"//696
#include "asm/uart_dev.h"
#include "system/event.h"
#include "gpio.h"
#include "typedef.h"
#include "malloc.h"//打印内存使用情况
#include "system/includes.h"
#include "generic/log.h"
#include "app_msg.h"
#include "key_event_deal.h"
#include "app_task.h"

#ifndef log_dbg
#define log_dbg(x, ...)  printf("\e[31m\e[1m" "[Debug]:  fun=%s Row=[%d]" x "\e[0m",__FUNCTION__,__LINE__, ## __VA_ARGS__)
#endif

#define U_DEBUG 1
#ifndef CONFIG_DEBUG_U
#define CONFIG_DEBUG_U(x)         (x & U_DEBUG)
#endif

#ifndef __U_SERIAL_H__
#define __U_SERIAL_H__

#define U_UART_RX_SIZE        (32)//0x100
#define U_UART_TX_SIZE        (32)//0x30
#define U_UART_DM_SIZE        (64)//0x100

#define U_UART_TASK_1   "uart_task_1"
#define U_UART_TASK_2   "uart_task_2"

#ifndef NO_CONFIG_PORT
#define NO_CONFIG_PORT						(-1)
#endif

#define MY_SIZE(x)  (sizeof(x)/sizeof(x[0]))

typedef enum {
    USER_GPIO_HI=1,//高阻态 High impedance
    USER_GPIO_OUT_H,//输出高 io实现
    USER_GPIO_OUT_L,//输出低 io实现
    USER_GPIO_IN_IO,//DIE 设为1 检测高低电平
    USER_GPIO_IN_AD,//DIE 设为0 检测ad值
    USER_GPIO_IN_IO_PU,//上拉 IO 输入
    USER_GPIO_IN_IO_PD,//下拉 IO 输入
    USER_GPIO_IN_AD_PU,//上拉 AD 输入
    USER_GPIO_IN_AD_PD,//下拉 AD 输入
    USER_GPIO_SET_MAX,
}GPIO_CTL;

typedef struct _io_info_{
    u32 pro;//io口
    u32 mult;//复用口
}IO_INFO;

typedef struct _SERIAL_BUFF_{
    u8 pRxBuffe[U_UART_RX_SIZE] __attribute__((aligned(4)));
    u8 pTxBuffe[U_UART_TX_SIZE] __attribute__((aligned(4)));
    u8 pDmBuffe[U_UART_DM_SIZE] __attribute__((aligned(4)));
    int leng_rx;
    int leng_tx;
    int leng_dm;
}SERIAL_BUFF;

typedef  enum {
    SERIAL_MODE_ISR,//中断中处理
    SERIAL_MODE_TASK,//任务中处理
    // SERIAL_MODE_ALL,//中断与任务中处理
}SERIAL_MODE;


typedef struct {
    //head
    u16 preamble;
    u8  type;
    u16 length;
    u8  crc8;
    u16 crc16;
    u8 *payload;
}serial_packer;

typedef struct _SERIAL_DIR_INFO_{
    bool en;
    u8 * name;
    u16 type;//USER_EVENT
    
    // u8 uid;//客户id u_mic_code_MAX
    IO_INFO rx;
    IO_INFO tx;
    SERIAL_BUFF *buff;
    SERIAL_MODE mode;//串口接收数据处理方式
    u32 leng_rx;
    u32 leng_tx;
    u32 leng_dm;
    u32 timeout;
    u32 baud;//
    serial_packer packer_rx;
    uart_bus_t * udev;

    void (*task)(void *arg);
    void (*rx_code)(void *arg,u8 *buff,u16 len);//串口接收处理
}SERIAL_DIR_INFO;

/**
 * @brief 唤醒 rx
 * 
 */
void u_serial_dir_wakeup_rx(SERIAL_DIR_INFO *info_dir);

/**
 * @brief 自定义串口处理handl
 * @param e 
 */
void u_serial_dir_event_handler(struct sys_event *e);

/**
 * serial open
*/
int u_serial_dir_open(SERIAL_DIR_INFO *info_dir);

/**
 * serial close
*/
int u_serial_dir_close(SERIAL_DIR_INFO *info_dir);

/**
 * @brief 发送串口数据
 * 
 * @param arg 
 * @param buf 发送的数据
 * @param len 发送数据的长度
 */
void u_serial_send_data_dir(void *arg,u8 *buf, u32 len);
// void u_serial_data_rx_handler(struct device_event *dev);
#endif