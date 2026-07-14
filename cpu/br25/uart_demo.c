

#include "typedef.h"
#include "system/event.h"
#include "system/includes.h"
#include "key_event_deal.h"


#define IO_TX_PIN   IO_PORTB_02
#define IO_RX_PIN   IO_PORTB_02
#define BAUD_RATE   115200

u8 uart_cbuf[64] __attribute__((aligned(4)));
u8 uart_rxbuf[16] __attribute__((aligned(4)));
u8 uart_txbuf[16] __attribute__((aligned(4)));
uart_bus_t *uart_bus = NULL;


extern void uart_isr_hook(void *arg, u32 status);
// static void uart_isr_hook(void *arg, u32 status)
// {
// 	if (status == UT_RX) {
// //	    app_task_put_key_msg(KEY_UART_RECEIVE, 0);
// 	}
//     if (status == UT_RX_OT) {
// 	}
// }
static void uart_send_data(u8 *buf, u32 len)
{
	if(uart_bus){
		uart_bus->write(buf, len);
	}
}

void uart_close(void)
{
    printf("uart_close");
    if (uart_bus) {
        uart_dev_close(uart_bus);
    }
}

u8 buf_user[4] = {0xff, 0x55, 0x01, 0x00};
void uart_send_test(void)
{
    printf("uart_send_test\n");
    uart_send_data(buf_user,sizeof(buf_user));
}

void uart_init_test()
{
    struct uart_platform_data_t ut = {0};
    ut.tx_pin = IO_TX_PIN;
    ut.rx_pin = IO_RX_PIN;
    ut.baud = BAUD_RATE;
    ut.rx_timeout = 10;
    ut.isr_cbfun = uart_isr_hook;
    ut.rx_cbuf = uart_cbuf;
    ut.rx_cbuf_size = 64;
    ut.frame_length = 10;
    uart_bus = (uart_bus_t *)uart_dev_open(&ut);
    if (uart_bus == NULL) {
         printf("open uart dev err\n");
         return;
    }
    //��Ҫ������IO����������ɾ������Ӱ�컽��RX����
    gpio_set_pull_down(ut.tx_pin,0);
    gpio_set_pull_up(ut.tx_pin,1);

    sys_timer_add(NULL, uart_send_test, 1000);


}

void pull_down_uart_io(void)
{
    gpio_set_direction(IO_TX_PIN,1);
    gpio_set_pull_up(IO_TX_PIN,0);
    gpio_set_pull_down(IO_TX_PIN,1);
    gpio_set_die(IO_TX_PIN,1);
}
