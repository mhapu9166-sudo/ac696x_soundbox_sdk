#include "system/includes.h"
#include "app_config.h"
#include "asm/pwm_led.h"
#include "tone_player.h"
#include "ui_manage.h"
#include "app_main.h"
#include "app_task.h"
#include "asm/charge.h"
#include "app_power_manage.h"
#include "app_charge.h"
#include "user_cfg.h"
#include "power_on.h"
#include "bt.h"
#include "soundcard/peripheral.h"
#include "audio.h"
#include "vm.h"
#include "timer.h"
#include "asm/cpu.h"
#include "asm/irflt.h"
#include "generic/typedef.h"
#include "ex_io_isr.h"

/*===========================================================================
 * 定时器及中断资源选择
 *
 * TIMER0/1/2/3 可选择OSC_24M作为时钟源
 * TIMER4/5/6/7 不支持
 *
 * IRFLT_OS 选择:
 *   TIMER0 = 0x4, TIMER1 = 0x5, TIMER2 = 0x6, TIMER3 = 0x7
 *============================================================================*/
#define CATCH_TIMER                 TIMER5
#define CATCH_IRQ_TIME_IDX          IRQ_TIME5_IDX
#define CATCH_TIME_REG              JL_TIMER5

/* 驱动状态 */
static u32 s_gpio = 0;
static ex_io_isr_handler_t s_handler = NULL;
static void *s_priv = NULL;
static u32 s_edge = EX_IO_ISR_EDGE_BOTH;

/*===========================================================================
 * 中断服务函数
 *
 * 定时器捕获模式下 CON[1:0] 表示当前捕获边沿：
 *   0b10 = 上升沿捕获, 0b11 = 下降沿捕获
 *
 * 双边沿通过 ISR 中切换 CON[1:0] 实现。
 *============================================================================*/
___interrupt
void ex_io_isr(void){
    u32 cur_mode = CATCH_TIME_REG->CON & 0b11;

    /* 清除中断标志 */
    CATCH_TIME_REG->CON |= BIT(14);

    /* 复位计数器 */
    CATCH_TIME_REG->CNT = 0;

    /*
     * 双边沿捕获：切换硬件触发边沿
     *
     * TIMER 捕获模式: CON[1:0] = 0b10 上升沿, 0b11 下降沿
     * 根据当前模式判断触发边沿，然后切换到相反模式
     */
    if (EX_IO_ISR_EDGE_BOTH == s_edge) {

        /* 关闭定时器 */
        CATCH_TIME_REG->CON = CATCH_TIME_REG->CON & (~0b11);
   
        if (cur_mode == EX_IO_ISR_EDGE_RISING) {         /* 当前为上升沿 → 上升沿触发 → 切到下降沿 */
            CATCH_TIME_REG->CON |=   EX_IO_ISR_EDGE_FALLING;
        } else {                         /* 当前为下降沿(0b11) → 下降沿触发 → 切到上升沿 */
            CATCH_TIME_REG->CON |=   EX_IO_ISR_EDGE_RISING;
        }
    }

    if (s_handler) {
        s_handler(s_priv, CATCH_TIME_REG->CON & 0b11);
    }
}


/*===========================================================================
 * 初始化外部IO中断
 *
 * 信号路径: GPIO → IRFLT输入(IN_CHNL1) → Timer捕获模式 → CPU中断
 *============================================================================*/
void ex_io_isr_init(u32 gpio, u32 edge, ex_io_isr_handler_t handler, void *priv)
{
    s_gpio = gpio;
    s_handler = handler;
    s_priv = priv;
    s_edge = edge;

    printf("ex_io_isr_init: gpio=%d, edge=%d\r\n", gpio, edge);

    /* 配置系统时钟 */
    clk_set("sys", OSC_Hz);
    s_edge = edge;

    /*-----------------------------------------------------------------------
     * GPIO配置：输入 + 数字使能
     * gpio_irflt_in(): 将GPIO连接到IRFLT输入通道(IN_CHNL1_SEL)
     *-----------------------------------------------------------------------*/
    gpio_irflt_in(gpio);
    gpio_set_direction(gpio, 1);
    gpio_set_die(gpio, 1);
    gpio_set_pull_up(gpio, 0);
    gpio_set_pull_down(gpio, 0);

    /*-----------------------------------------------------------------------
     * IRFLT模块配置
     *   RFLT_CON[7:4] = 0b1001, 分频1024
     *   RFLT_CON[3:2] = 0b11,   时钟源 PLL_48M
     *   RFLT_CON[0]   = 1,      模块使能
     *-----------------------------------------------------------------------*/
    JL_IR->RFLT_CON = 0;
    JL_IR->RFLT_CON |= BIT(7) | BIT(4);     /* div 1024 */
    JL_IR->RFLT_CON |= BIT(3) | BIT(2);     /* PLL_48M */
    JL_IR->RFLT_CON |= BIT(0);              /* enable */

    /*-----------------------------------------------------------------------
     * IOMAP：IRFLT输出 → 定时器
     * CON0[7:5] = IRFLT_OS: 选择捕获输出的目标定时器
     *-----------------------------------------------------------------------*/
    SFR(JL_IOMAP->CON0, 5, 3, CATCH_TIMER);

    /*-----------------------------------------------------------------------
     * IOMAP：CON1[27] = 1, 定时器时钟源选PLL_12M
     *-----------------------------------------------------------------------*/
    // JL_IOMAP->CON1 |= BIT(27);

    // 复位定时器
    CATCH_TIME_REG->CON = 0;
    CATCH_TIME_REG->CNT = 0;

    /*-----------------------------------------------------------------------
     * 配置定时器捕获模式
     *
     * CON[7:4]  = 0: 预分频1:1
     * CON[3:2]  = SSEL: timer 驱动源 (与 IOMAP CON1[27] 配合选 PLL_12M)
     * CON[1:0]  = MODE: 0b10=上升沿捕获, 0b11=下降沿捕获
     *
     * 注意: 0b01 是定时/计数模式(非捕获模式)，会导致定时器持续中断！
     *-----------------------------------------------------------------------
    *              00:使用 LSB 时钟作为 timer 的驱动源；
    *              01:使用 IO 口信号作为 timer 的驱动源；
    *              10:使用 OSC 时钟作为 timer 的驱动源；
    *              11:使用 RC 时钟作为 timer 的驱动源。
    *   CON[1:0]  = MODE1-0:工作模式选择
    *              00: timer 关闭；
    *              01: 定时/计数模式；
    *              10: IO 口上升沿捕获模式（当 IO 上升沿到来时，把 TxCNT 的值捕捉到 TxPR中）；
    *              11: IO 口下降沿捕获模式（当 IO 下降沿到来时，把 TxCNT 的值捕捉到 TxPR中）。
    -----------------------------------------------------------------------*/
    /*
     * 配置定时器捕获模式
     *
     * TIMER 硬件捕获模式: 0b10=上升沿捕获, 0b11=下降沿捕获
     * 0b01 是定时/计数模式(非捕获模式)，会导致定时器持续产生中断！
     */
    if (EX_IO_ISR_EDGE_RISING == edge) {
        DBG("EX_IO_ISR_EDGE_RISING");
        // gpio_set_pull_down(gpio, 1);
        SFR(CATCH_TIME_REG->CON, 0, 2, EX_IO_ISR_EDGE_RISING);      /* 上升沿捕获 */
    } else {
        /* FALLING 或 BOTH: 初始化为下降沿捕获 */
        DBG("EX_IO_ISR_EDGE_FALLING or BOTH");
        // gpio_set_pull_up(gpio, 1);
        SFR(CATCH_TIME_REG->CON, 0, 2, EX_IO_ISR_EDGE_FALLING);      /* 下降沿捕获 */
    }

    /* 清除pending标志 */
    CATCH_TIME_REG->CON |= BIT(14);

    /* 注册中断(优先级5) */
    request_irq(CATCH_IRQ_TIME_IDX, 5, ex_io_isr, 0);

    printf("ex_io_isr_init ok\r\n");
}

/*===========================================================================
 * 运行时改变触发边沿（仅软件过滤）
 *============================================================================*/
void ex_io_isr_set_edge(u32 edge)
{
    s_edge = edge;
    printf("ex_io_isr_set_edge: %d\r\n", edge);
}

/*===========================================================================
 * 获取最近一次捕获值
 *============================================================================*/
u16 ex_io_isr_get_capture(void)
{
    return CATCH_TIME_REG->PRD;
}

/*===========================================================================
 * 反初始化
 *============================================================================*/
void ex_io_isr_uninit(void)
{
    unrequest_irq(CATCH_IRQ_TIME_IDX);
    CATCH_TIME_REG->CON = 0;
    s_handler = NULL;
    s_priv = NULL;
    s_gpio = 0;
    printf("ex_io_isr_uninit\r\n");
}

static void ex_io_isr_test_handler(void *priv, u32 val)
{
    u32 gpio = (u32)priv;
    int level = gpio_read(gpio);
    DBG(">> IRQ! gpio=%d, val=%d\r\n",level, val);

}

static void ex_io_isr_loop_set_io(void *arg)
{
    static bool flag = 0;
    u32 gpio = (u32)arg;
    flag = !flag;
    // gpio_set_direction(gpio, 0);
    gpio_set_output_value(gpio, flag);
    // DBG("ex_io_isr_loop_set_io: gpio=%d, flag=%d\r\n", gpio, flag);
    // gpio_set_pull_down(gpio, !flag);
}

void ex_io_isr_debug_init(void)
{
    u32 test_io = IO_PORTA_06;      /* 产生测试波形的IO */
    u32 detect_io = IO_PORTB_06;    /* 中断检测输入IO */

    /* 初始化中断: 上升沿触发 */
    ex_io_isr_init(detect_io, EX_IO_ISR_EDGE_BOTH,
                   ex_io_isr_test_handler, (void *)detect_io);

    /* 配置测试IO并每100ms翻转一次 */
    gpio_set_die(test_io, 1);
    gpio_set_pull_up(test_io, 0);
    gpio_set_pull_down(test_io, 0);
    gpio_set_direction(test_io, 0);
    gpio_set_output_value(test_io, 0);
    sys_timer_add((void *)test_io, ex_io_isr_loop_set_io, 500);

    DBG("ex_io_isr_debug_init: test_io=PA10 -> detect_io=PB6\r\n");
}
