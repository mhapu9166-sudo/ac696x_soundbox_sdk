#include "system/includes.h"
#include "asm/iic_hw.h"
#include "asm/iic_soft.h"

/*
 * ============================================================================
 *  IIC 主从收发 demo
 * ============================================================================
 *  功能:
 *    - 主机线程: 周期性地向从机写一帧数据
 *    - 从机线程: 硬件 IIC 从机(中断 + 任务), 接收数据并打印
 *    - 通过宏 IIC_MASTER_USE_HW 区分主机使用"硬件 IIC"还是"软件 IIC"
 *    - 通过宏 IIC_DEMO_ROLE 区分本板角色(主机板/从机板/单芯片回环), 创建对应线程
 *
 *  使用说明:
 *    1. 主/从通常跑在两块板子上(本 SDK 硬件 IIC 只有一个外设, 主从不能同时占用
 *       同一外设):
 *         - 主机板: 把 IIC_DEMO_ROLE 设为 IIC_DEMO_ROLE_MASTER, 只创建主机线程
 *         - 从机板: 把 IIC_DEMO_ROLE 设为 IIC_DEMO_ROLE_SLAVE, 只创建从机线程
 *         - 单芯片回环: 把 IIC_DEMO_ROLE 设为 IIC_DEMO_ROLE_LOOPBACK, 同时创建
 *           主机线程和从机线程(主机用软件 IIC + 从机用硬件 IIC, 外部短接两组 GPIO)
 *         - 两块板 SCL/SCL、SDA/SDA、GND 对应相连
 *
 *    2. 本 SDK 软件 IIC(soft_iic)只实现了主机, 没有从机; 硬件 IIC(hw_iic)支持
 *       主机和从机两种角色。因此"从机"只能使用硬件 IIC。
 *
 *    3. board 配置:
 *         - 从机板: 打开 TCHFG_HW_I2C_ENABLE, 且把 hw_iic_cfg[].role 置为
 *           IIC_SLAVE(不显式设置会默认 0=IIC_MASTER, 从机收不到数据)。
 *         - 主机板: 用软件 IIC 时打开 TCHFG_SOFT_I2C_ENABLE(推荐, 省去硬件 IIC
 *           角色冲突); 用硬件 IIC 时打开 TCHFG_HW_I2C_ENABLE 且 role 置 IIC_MASTER。
 *         - 单芯片回环: 同时打开 TCHFG_SOFT_I2C_ENABLE 和 TCHFG_HW_I2C_ENABLE,
 *           且把 hw_iic_cfg[].role 置为 IIC_SLAVE, 再把软/硬 IIC 两组引脚外部短接。
 *
 *    4. 在应用初始化处调用 iic_demo_master_slave_main() 启动对应线程。
 * ============================================================================
 */

/* ------------------------------ 角色宏 ----------------------------------- */
#define IIC_DEMO_ROLE_MASTER    1
#define IIC_DEMO_ROLE_SLAVE     2
#define IIC_DEMO_ROLE_LOOPBACK  3   /* 单芯片回环: 主机(软 IIC)+从机(硬 IIC)同板运行 */
/* 本板角色: 主机板烧 MASTER, 从机板烧 SLAVE, 单芯片回环烧 LOOPBACK */
#define IIC_DEMO_ROLE           IIC_DEMO_ROLE_LOOPBACK

/* --------------------------- 主从共用参数 -------------------------------- */

/* 从机地址: 7bit 地址 0x30, 对应写地址 0x60 / 读地址 0x61 */
#define IIC_S_WADDR             0x60
#define IIC_S_RADDR             0x61

/* 一帧数据长度 / 从机接收缓冲区大小 */
#define IIC_BUF_SIZE            32

/* ============================ 主机侧(MASTER) ============================= */
#if IIC_DEMO_ROLE == IIC_DEMO_ROLE_MASTER || IIC_DEMO_ROLE == IIC_DEMO_ROLE_LOOPBACK

/* 主机使用硬件还是软件 IIC: 1=硬件 IIC, 0=软件 IIC —— 这是区分软件/硬件的宏 */
#define IIC_MASTER_USE_HW       0

/* 单芯片回环时硬件 IIC 外设已被从机占用, 主机只能用软件 IIC */
#if IIC_DEMO_ROLE == IIC_DEMO_ROLE_LOOPBACK && IIC_MASTER_USE_HW
#error "loopback: IIC_MASTER_USE_HW must be 0 (hw iic is occupied by slave)"
#endif

/* 主机设备号(硬件 IIC 与软件 IIC 各自的下标) */
#define IIC_M_DEV               0

/* 主机每写完一字节后的延时: 硬件主机必须, 等待从机响应中断; 软件主机 bit-bang
 * 自带时序, 置 0 即可 */
#if IIC_MASTER_USE_HW
#define IIC_M_DELAY             500
#else
#define IIC_M_DELAY             0
#endif

/* ----------------------------- 主机 API 封装 ------------------------------ */
/* 把主机要用的 IIC 接口统一抽象成 iic_m_xxx, 用宏切换硬件/软件实现 */
#if IIC_MASTER_USE_HW
#define iic_m_init(d)           hw_iic_init(d)
#define iic_m_uninit(d)         hw_iic_uninit(d)
#define iic_m_start(d)          hw_iic_start(d)
#define iic_m_stop(d)           hw_iic_stop(d)
#define iic_m_tx_byte(d, b)     hw_iic_tx_byte(d, b)
#define iic_m_rx_byte(d, a)     hw_iic_rx_byte(d, a)
#else
#define iic_m_init(d)           soft_iic_init(d)
#define iic_m_uninit(d)         soft_iic_uninit(d)
#define iic_m_start(d)          soft_iic_start(d)
#define iic_m_stop(d)           soft_iic_stop(d)
#define iic_m_tx_byte(d, b)     soft_iic_tx_byte(d, b)
#define iic_m_rx_byte(d, a)     soft_iic_rx_byte(d, a)
#endif

static u8 iic_m_txbuf[IIC_BUF_SIZE];

/*
 * 主机写一帧: start -> 发写地址 -> 发数据 -> stop
 * 返回实际写出的字节数(0 表示失败)
 */
static int iic_master_write(u8 *buf, int len)
{
    int i;
    u8 ret;
    u32 retry = 10;

    /* 发 start + 写地址, 带重试 */
    do {
        iic_m_start(IIC_M_DEV);
        ret = iic_m_tx_byte(IIC_M_DEV, IIC_S_WADDR);
        if (!ret && --retry) {
            continue;   /* 地址 NACK, 重新 start 重试 */
        }
        break;
    } while (retry);
    if (!ret) {
        iic_m_stop(IIC_M_DEV);
        return 0;
    }
    delay(IIC_M_DELAY);

    /* 发数据 */
    for (i = 0; i < len; i++) {
        ret = iic_m_tx_byte(IIC_M_DEV, buf[i]);
        if (!ret) {
            break;
        }
        delay(IIC_M_DELAY);
    }

    iic_m_stop(IIC_M_DEV);
    delay(IIC_M_DELAY);     /* stop 后需延时一段时间再 start */

    return i;
}

static void iic_master_task(void *arg)
{
    u8 seq = 0;

    printf("[iic master] run, %s\n", IIC_MASTER_USE_HW ? "hw iic" : "soft iic");

    for (int i = 0; i < IIC_BUF_SIZE; i++) {
        iic_m_txbuf[i] = (u8)i;
    }

    iic_m_init(IIC_M_DEV);

    while (1) {
        iic_m_txbuf[0] = (u8)(seq & 0xff);   /* 让首字节随帧号变化, 便于观察 */
        int n = iic_master_write(iic_m_txbuf, IIC_BUF_SIZE);
        printf("[iic master] ++++ write %d bytes, seq=%u\n", n, seq++);
        put_buf(iic_m_txbuf, IIC_BUF_SIZE);
        os_time_dly(5);
    }
}

#endif  /* IIC_DEMO_ROLE == IIC_DEMO_ROLE_MASTER || IIC_DEMO_ROLE == IIC_DEMO_ROLE_LOOPBACK */

/* ============================ 从机侧(SLAVE) ============================== */
#if IIC_DEMO_ROLE == IIC_DEMO_ROLE_SLAVE || IIC_DEMO_ROLE == IIC_DEMO_ROLE_LOOPBACK

/* 从机使用硬件 IIC 外设下标(此 SDK 硬件 IIC 只有 1 个外设, 固定 0) */
#define IIC_S_DEV               0

/* 从机使用中断 + 任务的方式接收, 避免 while(!iic_pnd) 阻塞浪费 CPU。
 * IIC 没有 DMA, 每传输 1 byte 触发 1 次中断, 所以主机必须每写完 1 byte 延时,
 * 以等待从机响应中断(iic stop 产生的 end 中断用于计算接收字节数及复位状态机)。
 */

enum {
    IIC_S_MSG_RX,       /* 收到一帧数据 */
};

struct iic_s_rx_statemachine {
    u8 *buf[2];         /* double buffer, 避免处理过程中被下次接收覆盖 */
    u32 b_size;
    bool toggle;
    u32 cur_cnt;
    u32 rx_cnt;
};

static u8 iic_s_rxbuf[2][IIC_BUF_SIZE];
static struct iic_s_rx_statemachine iic_s_rx;
static u8 iic_s_bus_occupy;     /* 用 start-end 包住, 过滤意外的 stop */

SET_INTERRUPT
static void iic_slave_isr(void)
{
    u8 byte;
    u8 is_addr = 0;

    if (hw_iic_get_pnd(IIC_S_DEV)) {
        hw_iic_clr_pnd(IIC_S_DEV);
        byte = hw_iic_slave_rx_byte(IIC_S_DEV, &is_addr);
        if (is_addr) {                              /* 收到地址字节 */
            iic_s_rx.cur_cnt = 0;
            iic_s_rx.rx_cnt = 0;
            if (byte == IIC_S_WADDR) {              /* 匹配本机写地址 */
                hw_iic_slave_rx_prepare(IIC_S_DEV, 1); /* 使能 ACK, 收数据 */
                iic_s_bus_occupy = 1;
            }
        } else {                                    /* 收到数据字节 */
            if (iic_s_rx.cur_cnt < iic_s_rx.b_size) {
                iic_s_rx.buf[iic_s_rx.toggle][iic_s_rx.cur_cnt++] = byte;
            }
            hw_iic_slave_rx_prepare(IIC_S_DEV, 1);  /* 触发下一字节接收并 ACK */
        }
    }
    if (hw_iic_get_end_pnd(IIC_S_DEV)) {            /* 收到 stop, 一帧结束 */
        hw_iic_clr_end_pnd(IIC_S_DEV);
        if (iic_s_bus_occupy) {
            iic_s_bus_occupy = 0;
            iic_s_rx.toggle = !iic_s_rx.toggle;
            iic_s_rx.rx_cnt = iic_s_rx.cur_cnt;
            os_taskq_post_msg("iic_slave", 2, IIC_S_MSG_RX, iic_s_rx.rx_cnt);
            iic_s_rx.cur_cnt = 0;
        }
        hw_iic_slave_rx_prepare(IIC_S_DEV, 0);      /* NACK, 等待下一个地址 */
    }
}

static void iic_slave_task(void *arg)
{
    int res;
    int msg[8];
    u32 rxlen;
    u8 *addr;

    printf("[iic slave] run\n");

    iic_s_rx.buf[0] = iic_s_rxbuf[0];
    iic_s_rx.buf[1] = iic_s_rxbuf[1];
    iic_s_rx.b_size = IIC_BUF_SIZE;
    iic_s_rx.toggle = 0;
    iic_s_rx.cur_cnt = 0;
    iic_s_rx.rx_cnt = 0;
    iic_s_bus_occupy = 0;

    hw_iic_init(IIC_S_DEV);
    hw_iic_slave_set_addr(IIC_S_DEV, IIC_S_WADDR, 1);  /* 设置从机地址并自动 ACK */
    request_irq(IRQ_IIC_IDX, 3, iic_slave_isr, 0);      /* 注册中断 */
    hw_iic_set_ie(IIC_S_DEV, 1);                        /* 使能字节传输中断 */
    hw_iic_set_end_ie(IIC_S_DEV, 1);                    /* 使能 stop 中断 */
    /* 初始关闭 ACK 并打开地址包自动 ACK, 只有收到本机地址才 ACK, 支持多从机 */
    hw_iic_slave_rx_prepare(IIC_S_DEV, 0);

    while (1) {
        res = os_taskq_pend("taskq", msg, 8);
        switch (res) {
        case OS_TASKQ:
            switch (msg[0]) {
            case Q_MSG:
                switch (msg[1]) {
                case IIC_S_MSG_RX:
                    rxlen = msg[2];
                    addr = iic_s_rx.buf[!iic_s_rx.toggle];
                    printf("[iic slave] ---- rx %u bytes: \n", rxlen);
                    put_buf(addr, rxlen);
                    break;
                }
                break;
            }
            break;
        }
    }
}

#endif  /* IIC_DEMO_ROLE == IIC_DEMO_ROLE_SLAVE || IIC_DEMO_ROLE == IIC_DEMO_ROLE_LOOPBACK */

/* ------------------------------- 入口函数 --------------------------------- */

void iic_demo_master_slave_main(void)
{
    printf("%s() %d\n", __func__, __LINE__);
#if IIC_DEMO_ROLE == IIC_DEMO_ROLE_MASTER
    os_task_create(iic_master_task, NULL, 20, 1024, 64, "iic_master");
#elif IIC_DEMO_ROLE == IIC_DEMO_ROLE_SLAVE
    os_task_create(iic_slave_task,  NULL, 21, 1024, 64, "iic_slave");
#elif IIC_DEMO_ROLE == IIC_DEMO_ROLE_LOOPBACK
    os_task_create(iic_master_task, NULL, 20, 1024, 64, "iic_master");
    os_task_create(iic_slave_task,  NULL, 21, 1024, 64, "iic_slave");
#endif
}
