#ifndef	_IIC_SOFT_H_
#define _IIC_SOFT_H_

#include "generic/typedef.h"

typedef const int soft_iic_dev;

struct soft_iic_config {
    int scl;
    int sda;
    u32 delay;
    u8 io_pu;
};

extern const struct soft_iic_config soft_iic_cfg[];

int soft_iic_init();
void soft_iic_uninit();
void soft_iic_suspend();
void soft_iic_resume();
void soft_iic_start();
void soft_iic_stop();
u8 soft_iic_tx_byte(u8 byte);
u8 soft_iic_rx_byte(u8 ack);
int soft_iic_read_buf(int chipid,int register_address,void *buf, int len);
int soft_iic_write_buf(int chipid,int register_address,const void *buf, int len);
#endif

