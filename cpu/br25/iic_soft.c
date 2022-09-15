//#include "system/init.h"
#include "asm/iic_soft.h"
#include "generic/gpio.h"
#include "app_config.h"

#define IIC_SCL_DIR(scl, val) \
    gpio_set_direction(scl, val)

#define IIC_SCL_SET_PU(scl, on) \
    gpio_set_pull_up(scl, on)

#define IIC_SCL_SET_PD(scl, on) \
    gpio_set_pull_down(scl, on)

#define IIC_SCL_SET_DIE(scl, on) \
    gpio_set_die(scl, on)

#define IIC_SCL_H(scl)    \
    gpio_direction_output(scl, 1)

#define IIC_SCL_L(scl)    \
    gpio_direction_output(scl, 0)

#define IIC_SDA_DIR(sda, val) \
    gpio_set_direction(sda, val)

#define IIC_SDA_SET_PU(sda, on) \
    gpio_set_pull_up(sda, on)

#define IIC_SDA_SET_PD(sda, on) \
    gpio_set_pull_down(sda, on)

#define IIC_SDA_SET_DIE(sda, on) \
    gpio_set_die(sda, on)

#define IIC_SDA_H(sda)    \
    gpio_direction_output(sda, 1)

#define IIC_SDA_L(sda)    \
    gpio_direction_output(sda, 0)

#define IIC_SDA_READ(sda) \
    gpio_read(sda)

#define iic_get_id(iic)     (iic)

static inline u32 iic_get_scl()
{
    //u8 id = iic_get_id(iic);
    return TCFG_SW_I2C0_CLK_PORT;//soft_iic_cfg[id].scl;
}

static inline u32 iic_get_sda()
{
   // u8 id = iic_get_id(iic);
    return TCFG_SW_I2C0_DAT_PORT; //soft_iic_cfg[id].sda;
}

static inline u32 iic_get_delay()
{
    //u8 id = iic_get_id(iic);
    return TCFG_SW_I2C0_DELAY_CNT;//soft_iic_cfg[id].delay;
}

static inline u32 iic_get_io_pu()
{
    //u8 id = iic_get_id(iic);
    return 1;//soft_iic_cfg[id].io_pu;
}


int soft_iic_init()
{
    u32 scl, sda;

    scl = iic_get_scl();
    sda = iic_get_sda();

    IIC_SCL_DIR(scl, 0);
    IIC_SCL_SET_PD(scl, 0);
    IIC_SCL_SET_DIE(scl, 1);
    IIC_SCL_H(scl);
    IIC_SDA_DIR(sda, 0);
    IIC_SDA_SET_PD(sda, 0);
    IIC_SDA_SET_DIE(sda, 1);
    IIC_SDA_H(sda);
    if (iic_get_io_pu()) {
        IIC_SCL_SET_PU(scl, 1);
        IIC_SDA_SET_PU(sda, 1);
    } else {
        IIC_SCL_SET_PU(scl, 0);
        IIC_SDA_SET_PU(sda, 0);
    }
    return 0;
}

void soft_iic_uninit()
{
    u32 scl, sda;

    scl = iic_get_scl();
    sda = iic_get_sda();

    IIC_SCL_DIR(scl, 1);
    IIC_SCL_SET_PU(scl, 0);
    IIC_SCL_SET_PD(scl, 0);
    IIC_SCL_SET_DIE(scl, 0);
    IIC_SDA_DIR(sda, 1);
    IIC_SDA_SET_PU(sda, 0);
    IIC_SDA_SET_PD(sda, 0);
    IIC_SDA_SET_DIE(sda, 0);
}

void soft_iic_suspend()
{
    u32 scl, sda;

    scl = iic_get_scl();
    sda = iic_get_sda();

    IIC_SCL_SET_DIE(scl, 0);
    IIC_SDA_SET_DIE(sda, 0);
}

void soft_iic_resume()
{
    u32 scl, sda;

    scl = iic_get_scl();
    sda = iic_get_sda();

    IIC_SCL_SET_DIE(scl, 1);
    IIC_SDA_SET_DIE(sda, 1);
}

#if TCFG_IIC_MULT_WITH_SD

/*********************************************************************************************************//**
  * @brief  sd_io_suspend sd_io_resume
  * @param  sdx: 0表示SD0,1表示sd1
  * @param  sd_io: 0表示cmd脚,1表示clk脚,2表示DATA脚
  * @retval 0:成功，1:失败
  ***********************************************************************************************************/
extern u8 sd_io_suspend(u8 sdx, u8 sd_io);
extern u8 sd_io_resume(u8 sdx, u8 sd_io);

static int sd_iic_resume;

static void sd_mult_iic_suspend(void) 
{
    if(sd_iic_resume) {
        printf("%s-count",__func__,sd_iic_resume);
        return;
    }
__retry:
    if(sd_io_suspend(0,1)) {
        os_time_dly(1);
        printf("wait,%s",__func__);
        goto __retry;
    }
    sd_iic_resume++;
}

static void sd_mult_iic_resume(void)
{
    if(sd_iic_resume) {
        sd_iic_resume--;
        if(!sd_iic_resume) {
            sd_io_resume(0,1);
        }
    }
}

#else

static void sd_mult_iic_suspend(void) 
{

}

static void sd_mult_iic_resume(void)
{

}

#endif


void soft_iic_start()
{
    u32 scl, sda, dly_t;

    sd_mult_iic_suspend();

    scl = iic_get_scl();
    sda = iic_get_sda();
    dly_t = iic_get_delay();

    IIC_SDA_H(sda);
    delay(dly_t);

    IIC_SCL_H(scl);
    delay(dly_t * 2);

    IIC_SDA_L(sda);
    delay(dly_t);

    IIC_SCL_L(scl);
    delay(dly_t);
}

void soft_iic_stop()
{
    u32 scl, sda, dly_t;

    scl = iic_get_scl();
    sda = iic_get_sda();
    dly_t = iic_get_delay();

    IIC_SDA_L(sda);
    delay(dly_t);

    IIC_SCL_H(scl);
    delay(dly_t * 2);

    IIC_SDA_H(sda);
    delay(dly_t);

    sd_mult_iic_resume();
}

static u8 soft_iic_check_ack()
{
    u8 ack;
    u32 scl, sda, dly_t;

    scl = iic_get_scl();
    sda = iic_get_sda();
    dly_t = iic_get_delay();

    IIC_SDA_DIR(sda, 1);
    IIC_SCL_L(scl);
    delay(dly_t);

    IIC_SCL_H(scl);
    delay(dly_t);

    if (IIC_SDA_READ(sda) == 0) {
        ack = 1;
    } else {
        ack = 0;
    }
    delay(dly_t);

    IIC_SCL_L(scl);
    delay(dly_t);
    IIC_SDA_DIR(sda, 0);
    IIC_SDA_L(sda);

    return ack;
}

static void soft_iic_rx_ack()
{
    u32 scl, sda, dly_t;

    scl = iic_get_scl();
    sda = iic_get_sda();
    dly_t = iic_get_delay();

    IIC_SDA_L(sda);
    delay(dly_t);

    IIC_SCL_H(scl);
    delay(dly_t * 2);

    IIC_SCL_L(scl);
    delay(dly_t);
}

static void soft_iic_rx_nack()
{
    u32 scl, sda, dly_t;

    scl = iic_get_scl();
    sda = iic_get_sda();
    dly_t = iic_get_delay();

    IIC_SDA_H(sda);
    delay(dly_t);

    IIC_SCL_H(scl);
    delay(dly_t * 2);

    IIC_SCL_L(scl);
    delay(dly_t);
}

u8 soft_iic_tx_byte( u8 byte)
{
    u8 i, ret;
    u32 scl, sda, dly_t;

    scl = iic_get_scl();
    sda = iic_get_sda();
    dly_t = iic_get_delay();


    IIC_SCL_L(scl);
    for (i = 0; i < 8; i++) {  //MSB FIRST
        if ((byte << i) & 0x80) {
            IIC_SDA_H(sda);
        } else {
            IIC_SDA_L(sda);
        }
        delay(dly_t);

        IIC_SCL_H(scl);
        delay(dly_t * 2);

        IIC_SCL_L(scl);
        delay(dly_t);
    }
    return soft_iic_check_ack();
}

u8 soft_iic_rx_byte( u8 ack)
{
    u8 byte = 0, i;
    u32 scl, sda, dly_t;

    scl = iic_get_scl();
    sda = iic_get_sda();
    dly_t = iic_get_delay();

    IIC_SDA_DIR(sda, 1);
	gpio_set_die(sda,1);

    for (i = 0; i < 8; i++) {
        delay(dly_t);

        IIC_SCL_H(scl);
        delay(dly_t);

        byte = byte << 1;
        if (IIC_SDA_READ(sda)) {
			//printf("byte1111=%d/n",byte);
            byte |= 1;
        }
        delay(dly_t);

        IIC_SCL_L(scl);
        delay(dly_t);
    }

    IIC_SDA_DIR(sda, 0);
    if (ack) {
        soft_iic_rx_ack();
    } else {
        soft_iic_rx_nack();
    }
	//printf("byte=%d/n",byte);

    return byte;
}


int soft_iic_read_buf(int chipid,int register_address,void *buf, int len)
{
    int i = 0;

    if (!buf || !len) {
        return -1;
    }
		soft_iic_start();
	soft_iic_tx_byte(chipid);
    for (i = 0; i < len - 1; i++) {
        ((u8 *)buf)[i] = soft_iic_rx_byte(1);

    }
    ((u8 *)buf)[len - 1] = soft_iic_rx_byte(0);
	soft_iic_stop();
    return len;
}

int soft_iic_write_buf(int chipid,int register_address, const void *buf, int len)
{
    int i;
    u8 ack;

    if (!buf || !len) {
        return -1;
    }
		soft_iic_start();
	soft_iic_tx_byte(chipid);
    for (i = 0; i < len; i++) {
        ack = soft_iic_tx_byte(((u8 *)buf)[i]);
        if (ack == 0) {
            break;
        }
    }
		soft_iic_stop();
    return i;
}

