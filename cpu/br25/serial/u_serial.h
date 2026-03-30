
#define U_SERIAL_MODE_EN

#include "u_serial_dir.h"

#ifndef __U_SERIAL_H__
#define __U_SERIAL_H__


typedef struct _SERIAL_INFO_{
    bool en;//模块使能
    u8 * name;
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
 * serial open
 * 
 * 可外部调用
*/
int u_serial_dir_open(SERIAL_DIR_INFO *serial);


/**
 * @brief 串口io设置为io输入下来
 * 
 */
void u_serial_pull_down_io(void);

/**
 * @brief 唤醒 rx
 * 
 */
void u_serial_wakeup_rx(void);

/**
 * @brief 自定义串口处理handl
 * 
 * @param e 
 */
void u_serial_device_event_handler(struct sys_event *e);

/**
 * @brief 串口初始化
 * 
 * @return int 0：成功 其他：失败
 */
int u_serial_init(void);

/**
 * @brief 关闭串口
 * 
 */
void u_serial_close(void);

/**
 * @brief 发送串口数据
 * 
 * @param index 串口索引
 * @param buf 发送的数据
 * @param len 发送数据的长度
 */
void u_serial_send_data(int index,u8 *buf, u32 len);
// void u_serial_data_rx_handler(struct device_event *dev);
#endif