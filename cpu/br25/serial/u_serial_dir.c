//serial 模块
#include "u_serial_dir.h"
#include "u_serial.h"



#define LOG_TAG_CONST        U_SERIAL_DIR
#define LOG_TAG             "[U_SERIAL_DIR]"
#define LOG_ERROR_ENABLE
#define u_log_debug_ENABLE
#define LOG_INFO_ENABLE
#define LOG_DUMP_ENABLE
#define LOG_CLI_ENABLE
#include "u_debug.h"
static SERIAL_DIR_INFO* serial_dir[10];

/**
 * @brief my_malloc
 *
 * @param size
 * @return char*
 */
char *my_malloc(int size){
    char *buff = malloc(size);
    if(buff){
        memset(buff,0,size);
    }
    return buff;
}

static void my_put_u8hex(u8 dat){
    u8 tmp;
    tmp = dat / 16;
    if (tmp < 10) {
        putchar(tmp + '0');
    } else {
        putchar(tmp - 10 + 'A');
    }
    tmp = dat % 16;
    if (tmp < 10) {
        putchar(tmp + '0');
    } else {
        putchar(tmp - 10 + 'A');
    }
    putchar(0x20);
}


/**
 * @brief 设置gpio状态
 *
 * @param gpio io口
 * @param ctl 需要设置的状态
 * @param delay_cnt 设置io状态之后延时时间 在设置为输入立马读取ad值时需要用到
 */
// AT(.amr_code)
void u_comm_gpio_set(u32 gpio,GPIO_CTL ctl,int delay_cnt){

    if(NO_CONFIG_PORT==gpio)return;

    // log_debug("ctl=%d",ctl);
    switch(ctl){
    case USER_GPIO_HI:
    case USER_GPIO_IN_IO:
        gpio_set_direction(gpio, 1);  gpio_set_pull_down(gpio, 0);
        gpio_set_pull_up(gpio, 0);    gpio_set_die(gpio, 1);
        break;
    case USER_GPIO_IN_AD:
        gpio_set_direction(gpio, 1);  gpio_set_pull_down(gpio, 0);
        gpio_set_pull_up(gpio, 0);    gpio_set_die(gpio, 0);
        break;
    case USER_GPIO_OUT_H:
        gpio_set_direction(gpio, 0);  gpio_set_pull_down(gpio, 0);
        gpio_set_pull_up(gpio, 0);    gpio_set_die(gpio, 1);
        gpio_direction_output(gpio, 1);
        break;
    case USER_GPIO_OUT_L:
        gpio_set_direction(gpio, 0);  gpio_set_pull_down(gpio, 0);
        gpio_set_pull_up(gpio, 0);    gpio_set_die(gpio, 1);
        gpio_direction_output(gpio, 0);
        break;
    case USER_GPIO_IN_IO_PU:
        gpio_set_direction(gpio, 1);  gpio_set_pull_down(gpio, 0);
        gpio_set_pull_up(gpio, 1);    gpio_set_die(gpio, 1);
        break;
    case USER_GPIO_IN_IO_PD:
        gpio_set_direction(gpio, 1);  gpio_set_pull_down(gpio, 1);
        gpio_set_pull_up(gpio, 0);    gpio_set_die(gpio, 1);
        break;
    case USER_GPIO_IN_AD_PU:
        gpio_set_direction(gpio, 1);  gpio_set_pull_down(gpio, 0);
        gpio_set_pull_up(gpio, 1);    gpio_set_die(gpio, 0);
        break;
    case USER_GPIO_IN_AD_PD:
        gpio_set_direction(gpio, 1);  gpio_set_pull_down(gpio, 1);
        gpio_set_pull_up(gpio, 0);    gpio_set_die(gpio, 0);
        break;
    default:
        break;
    }

    if(delay_cnt){
        delay(delay_cnt);
    }
}


/**
 * @brief rx code
 * @param buff rx buff
 * @param len rx read data leng
 */
static void u_serial_dir_rx_code(void *arg,u8 *buff,u16 len){
    log_debug();
    for(int i=0;i<len;i++){
        my_put_u8hex(buff+i);
    }
}

/**
 * @brief 发送串口数据
 * 
 * @param arg 
 * @param buf 发送的数据
 * @param len 发送数据的长度
 */
void u_serial_send_data_dir(void *arg,u8 *buf, u32 len){
    SERIAL_DIR_INFO * info_dir=arg;
	if(info_dir && info_dir->udev && len<=info_dir->buff->leng_tx){
        g_printf("uart send data len=%d",len);
        memset(info_dir->buff->pTxBuffe,0,info_dir->buff->leng_tx);
        memcpy(info_dir->buff->pTxBuffe,buf,len);
		info_dir->udev->write(info_dir->buff->pTxBuffe, len);
	}
}

static void u_task(void *arg){
    SERIAL_DIR_INFO * info_dir=arg;
    const uart_bus_t *uart_bus = info_dir->udev;
    int ret;

    log_debug("uart_u_task start name=%s p=%x\n",info_dir->name,info_dir);
    if(!info_dir)return;
    while (1) {
        memset(info_dir->buff->pRxBuffe,0x0,info_dir->buff->leng_rx);
        //uart_bus->read()在尚未收到串口数据时会pend信号量，挂起task，直到UART_RX_PND或UART_RX_OT_PND中断发生，post信号量，唤醒task
        info_dir->packer_rx.length = uart_bus->read(info_dir->buff->pRxBuffe, info_dir->buff->leng_rx, 0);
        if(!info_dir->packer_rx.length)continue;
        // memcpy(info_dir->buff->pTxBuffe,info_dir->buff->pRxBuffe,info_dir->packer_rx.length);
        // uart_bus->write(info_dir->buff->pTxBuffe,info_dir->packer_rx.length);
        if(info_dir->rx_code){
            info_dir->rx_code(arg,info_dir->buff->pRxBuffe,info_dir->packer_rx.length);
        }else{
            u_serial_dir_rx_code(arg,info_dir->buff->pRxBuffe,info_dir->packer_rx.length);
        }
    }
}

static void u_serial_dir_isr_cb(void *arg, u32 status){
    const uart_bus_t *ubus = arg;
    struct sys_event e;
    SERIAL_DIR_INFO *info_dir=NULL;

    for(int i=0;i<MY_SIZE(serial_dir);i++){
        if(serial_dir[i]&& ubus==serial_dir[i]->udev){
            info_dir=serial_dir[i];
            break;
        }
    }
    if(!info_dir)return;

    //当CONFIG_UARTx_ENABLE_TX_DMA（x = 0, 1）为1时，不要在中断里面调用ubus->write()，因为中断不能pend信号量
    if (status == UT_RX) {
        // log_debug("uart_rx_isr\n");
        e.type = SYS_USER_EVENT;
        e.arg = (void *)DEVICE_EVENT_FROM_UART_RX_OVERFLOW;
        e.u.dev.event = DEVICE_EVENT_CHANGE;
        e.u.dev.value = (int)info_dir;
        sys_event_notify(&e);
    }else if (status == UT_RX_OT) {
        // log_debug("uart_rx_ot_isr\n");
        e.type = SYS_USER_EVENT;
        e.arg = (void *)DEVICE_EVENT_FROM_UART_RX_OUTTIME;
        e.u.dev.event = DEVICE_EVENT_CHANGE;
        e.u.dev.value = (int)info_dir;
        sys_event_notify(&e);
    }
}

/**
 * @brief 唤醒 rx
 * 
 */
void u_serial_dir_wakeup_rx(SERIAL_DIR_INFO *info_dir){
    if(info_dir && info_dir->en && NO_CONFIG_PORT!=info_dir->rx.pro){
        gpio_set_pull_down(info_dir->rx.pro,0);
        gpio_set_pull_up(info_dir->rx.pro,1);
    }
}

/**
 * @brief open dev
 * 
 */
static int u_uart_dev_open(SERIAL_DIR_INFO *info_dir){
    struct uart_platform_data_t ut = {0};
    ut.tx_pin = info_dir->tx.pro;
    ut.rx_pin = info_dir->rx.pro;
    ut.baud = info_dir->baud;
    ut.rx_timeout = 10;
    if(SERIAL_MODE_ISR==info_dir->mode){
        ut.isr_cbfun = u_serial_dir_isr_cb;
    }else if(SERIAL_MODE_TASK==info_dir->mode){        
        info_dir->task=u_task;//注释掉则是使用终端方式处理
    }
    ut.rx_cbuf = info_dir->buff->pDmBuffe;
    ut.rx_cbuf_size = info_dir->buff->leng_dm;
    ut.frame_length = info_dir->buff->leng_dm/2;
    info_dir->udev = (uart_bus_t *)uart_dev_open(&ut);
    if (info_dir->udev == NULL) {
        info_dir->en = false;
        log_error("open uart dev err \n");
        return -1;
    }

    for(int i=0;i<MY_SIZE(serial_dir);i++){
        if(!serial_dir[i]){
            serial_dir[i] = info_dir;
            break;
        }
    }

    //需要将串口IO上拉，不可删除，会影响唤醒RX功能
    u_serial_dir_wakeup_rx(info_dir);

    log_debug("u uart dev %s open ok",info_dir->name);
    return 0;
}

/**
 * @brief 自定义串口处理handl
 * @param e 
 */
void u_serial_dir_event_handler(struct sys_event *e){
    
    SERIAL_DIR_INFO *info_dir=e->u.dev.value;

    info_dir->packer_rx.length = info_dir->udev->read(info_dir->buff->pRxBuffe, info_dir->buff->leng_rx, 0);
    log_debug("---{%x %x} {%x} read data leng=%d data[0]=%d",
    info_dir,
    info_dir+1,
    info_dir,info_dir->packer_rx.length,
    info_dir->buff->pRxBuffe[0]);

    if(!info_dir->packer_rx.length){
        return;
    }

    if(info_dir->rx_code){
        info_dir->rx_code(info_dir,info_dir->buff->pRxBuffe,info_dir->packer_rx.length);
    }else{
        u_serial_dir_rx_code(info_dir,info_dir->buff->pRxBuffe,info_dir->packer_rx.length);
    }
    return;
}

/**
 * @brief 串口 io 前期初始化
 * 
 * @param info_dir 
 * @return int 
 */
static int u_serial_dir_data_init(SERIAL_DIR_INFO *info_dir){

    if(!info_dir || \
        NO_CONFIG_PORT==info_dir->rx.pro || \
        !info_dir->baud){
        return -1;
    }

    u_comm_gpio_set(info_dir->rx.mult,USER_GPIO_HI,0);
    u_comm_gpio_set(info_dir->tx.mult,USER_GPIO_HI,0);

    info_dir->packer_rx.payload=info_dir->buff->pRxBuffe;

    return 0;
}

/**
 * info_dir open
*/
int u_serial_dir_open(SERIAL_DIR_INFO *info_dir){
    SERIAL_BUFF *buff=NULL;
    log_dbg("info dir p=0x%x",info_dir);
    if(!info_dir || !info_dir->name || !info_dir->en){
        return -1;
    }
    buff = my_malloc(sizeof(SERIAL_BUFF));
    if(!buff){
        log_error(" malloc error");
        return -1;
    }

    buff->leng_rx=U_UART_RX_SIZE,
    buff->leng_tx=U_UART_TX_SIZE,
    buff->leng_dm=U_UART_DM_SIZE,

    info_dir->buff=buff;

    if(u_serial_dir_data_init(info_dir)){
        log_error(" data init error");
        info_dir->en=false;
    }else if(u_uart_dev_open(info_dir)){
        log_error(" dev open error");
        info_dir->en=false;
    }else if(info_dir->task){
        info_dir->en=true;
        int ret=os_task_create(info_dir->task, info_dir, 31, 256, 64,   info_dir->name);
        log_debug(" ret:%d",ret);
    }

    if(!info_dir->en){
        free(buff);
        return -1;
    }

    return 0;
}

/**
 * info_dir close
*/
int u_serial_dir_close(SERIAL_DIR_INFO *info_dir){
    if(!info_dir)return -1;

    if(info_dir->en && NO_CONFIG_PORT!=info_dir->rx.pro){
        u_comm_gpio_set(info_dir->rx.pro,USER_GPIO_IN_IO_PD,0);
    }

    if(info_dir->udev){
        uart_dev_close(info_dir->udev);
        os_task_del_req(info_dir->name);
        printf("uart %s close\r\n",info_dir->name);
        info_dir->udev=NULL;
    }

    info_dir->en=false;
    return 0;
}