#include "device/device.h"
#include "ioctl_cmds.h"
#include "asm/spi.h"
#include "printf.h"
#include "gpio.h"
#include "device_drive.h"
#include "malloc.h"

#ifndef _INSIDE_NORFLASH_H_
#define _INSIDE_NORFLASH_H_


#define IOCTL_SFCN_CMD_DEFINE(cmd) 					(('S' << 24) | ('F' << 16) | ('N' << 8) | (cmd << 0))

#define IOCTL_SFC_NORFLASH_READ_NO_ENC             	IOCTL_SFCN_CMD_DEFINE(1)
#define IOCTL_SFC_NORFLASH_WRITE_NO_ENC           	IOCTL_SFCN_CMD_DEFINE(2)



#define TCFG_FAT_FLASH_ENABLE  ENABLE
#define TCFG_FAT_INSERT_FLASH_SIZE	  	(512*1024)//大小与ini里面的大小一致
//#define TCFG_FAT_INSERT_FLASH_BASE	  	0x17e000 //1.5m - 8k开始 内置FLASH虚拟文件系统空间基础地址

//DEV_LOGO 与 DEV_NAME 保持一致 才能使用mount命令挂载到文件系统
#define FATFS_IN_FLASH_DEV_LOGO "fat_infs"   //设备 logo
#define FATFS_IN_FLASH_DEV_NAME "fat_infs"   //设备名称
#define FATFS_IN_FLASH_FS_TYPE "fat"   //fs_type
#define FATFS_IN_FLASH_FILE_NAME "FATFSI"   //文件名称 与ini对应
#define SDFILE_INSIDE_FAT_ROOT_PATH       	SDFILE_MOUNT_PATH"/EXT_RESERVED" //app区：/app 扩展区： /EXT_RESERVED


struct sfc_no_enc_wr {
    u8 *buf;
    u32 addr;
    u32 len;
};

struct norflash_sfc_dev_platform_data {
    const struct sfc_spi_platform_data *sfc_spi_pdata;
    const u8  *path;        //分区路径,内置flash 需要在ini分配好空间
    u32 start_addr;         //分区起始地址
    u32 size;               //分区大小，若只有1个分区，则这个参数可以忽略
    u8  igore_overlaps;     //忽略分区检查,匹配检查分区
};
#define NORFLASH_SFC_DEV_PLATFORM_DATA_BEGIN(data) \
	struct norflash_sfc_dev_platform_data data = {
	// const struct norflash_sfc_dev_platform_data data = {

#define NORFLASH_SFC_DEV_PLATFORM_DATA_END()  \
};

extern const struct device_operations inside_norflash_fat_fs_dev_ops;
#endif
