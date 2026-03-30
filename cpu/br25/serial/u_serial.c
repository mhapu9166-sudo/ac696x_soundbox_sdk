//serial 模块
#include "serial/u_serial.h"



#define LOG_TAG_CONST        U_SERIAL
#define LOG_TAG             "[U_SERIAL]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_DUMP_ENABLE
#define LOG_CLI_ENABLE
#include "u_debug.h"

#ifdef U_SERIAL_MODE_EN
static void u_serial_rx_code(void *arg,u8 *buff,u16 len);
SERIAL_DIR_INFO info_serial[]={
    [0]={
    .en=true,
    .name=U_UART_TASK_1,
    .rx={.mult=NO_CONFIG_PORT,.pro=IO_PORTA_04},
    .tx={.mult=NO_CONFIG_PORT,.pro=IO_PORTB_04},
    .baud=115200,
    .timeout=5,
    .mode=SERIAL_MODE_TASK,
    .rx_code=u_serial_rx_code,
    },
    // [1]={
    // .en=false,
    // .name=U_UART_TASK_2,
    // .rx={.mult=NO_CONFIG_PORT,.pro=IO_PORTA_08},
    // .tx={.mult=NO_CONFIG_PORT,.pro=IO_PORTA_08},
    // .baud=115200,
    // .timeout=5,
    // .mode=SERIAL_MODE_TASK,
    // },
};
#endif

/**
 * @brief rx code
 * 
 * @param index 用户id
 * @param buff rx buff
 * @param len rx read data leng
 */
static void u_serial_rx_code(void *arg,u8 *buff,u16 len){
    SERIAL_DIR_INFO * info_dir=arg;
    
    //回显
    if(NO_CONFIG_PORT!=info_dir->tx.pro){
        memcpy(info_dir->buff->pTxBuffe,info_dir->buff->pRxBuffe,info_dir->packer_rx.length);
        info_dir->udev->write(info_dir->buff->pTxBuffe,info_dir->packer_rx.length);
    }

    //malloc 方法在消息池已经爆掉的情况下有改了导致内存没有free掉
    char *rbuff=malloc(len);
    memcpy(rbuff,buff,len);
    int ret=app_task_put_usr_msg(APP_MSG_USER, 2,len,rbuff);
    if(ret)free(rbuff);
}

/**
 * @brief 发送数据
 * 
 * @param index 那个串口发送
 * @param buf 数据
 * @param len 数据长度
 * 
 */
 void u_serial_send_data(int index,u8 *buf, u32 len){
    if(index<0 || index>=MY_SIZE(info_serial) || !info_serial[index].en)return;
    u_serial_send_data_dir(&info_serial[index],buf,len);
}

/**
 * @brief 串口初始化
 * 
 * @return int 0：成功 其他：失败
 */
int u_serial_init(void){

    #ifdef U_SERIAL_MODE_EN
    log_debug("u serial init ling ----serial number=%d",MY_SIZE(info_serial));
    sys_clk_set(192*1000000);
    for(int i=0;i<MY_SIZE(info_serial);i++){
        u_serial_dir_open(&info_serial[i]);
    }

    log_debug("u serial init ok");

    #endif
    return 0;
}

/**
 * @brief 串口io设置为io输入下来
 * 
 */
void u_serial_pull_down_io(void){
    #ifdef U_SERIAL_MODE_EN
    SERIAL_DIR_INFO *serial=NULL;

    for(int i=0;i<MY_SIZE(info_serial);i++){
        serial=&info_serial[i];
        if(serial->en)u_comm_gpio_set(serial->rx.pro,USER_GPIO_IN_IO_PD,0);
    }
    #endif
}

/**
 * @brief 唤醒 rx
 * 
 */
void u_serial_wakeup_rx(void){
    #ifdef U_SERIAL_MODE_EN
    for(int i=0;i<MY_SIZE(info_serial);i++){
        u_serial_dir_wakeup_rx(&info_serial[i]);        
        info_serial[i].rx_code=u_serial_rx_code;
    }
    #endif
}

/**
 * @brief 关闭串口
 * 
 */
void u_serial_close(void){
    #ifdef U_SERIAL_MODE_EN
    for(int i=0;i<MY_SIZE(info_serial);i++){
        u_serial_dir_close(&info_serial[i]);
    }
    #endif
}