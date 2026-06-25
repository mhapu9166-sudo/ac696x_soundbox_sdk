#ifndef __EX_IO_ISR_H__
#define __EX_IO_ISR_H__

#ifndef OSC_Hz
#define		OSC_Hz		19200000
#endif

/* 外部IO中断触发边沿 */
enum ex_io_isr_edge {
    EX_IO_ISR_EDGE_BOTH    = 0b00,     /* 双沿捕获 */
    EX_IO_ISR_EDGE_RISING  = 0b10,     /* 上升沿捕获 */
    EX_IO_ISR_EDGE_FALLING = 0b11,     /* 下降沿捕获 */
};

typedef struct ex_io_irflt_gpio {
    u32 gpio;
    u8 edge;
} ex_io_irflt_gpio_t;

/* 中断回调函数类型
 * priv: 注册时传入的私有数据
 * val: 传值
 */
typedef void (*ex_io_isr_handler_t)(void *priv, u16 val);

/* 初始化外部IO中断
 * gpio:    IO引脚，如 IO_PORTB_06
 * edge:    触发边沿，EX_IO_ISR_EDGE_RISING/FALLING/BOTH
 * handler: 中断回调函数，为NULL则不注册回调
 * priv:    回调函数的私有参数
 */
void ex_io_isr_init(u32 gpio, u32 edge, ex_io_isr_handler_t handler, void *priv);

/* 运行时改变触发边沿 */
void ex_io_isr_set_edge(u32 edge);

/* 获取最近一次捕获的定时器值 */
u16 ex_io_isr_get_capture(void);

/* 反初始化，注销中断并释放资源 */
void ex_io_isr_uninit(void);

#endif
