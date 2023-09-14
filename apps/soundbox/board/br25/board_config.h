#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

/*
 *  板级配置选择
 */


#ifdef  CONFIG_AC608N

#define CONFIG_BOARD_AC6082_DEMO
// #define CONFIG_BOARD_AC6082_IAP

#else

#define CONFIG_BOARD_AC696X_DEMO

#endif


#include "board_ac696x_demo/board_ac696x_demo_cfg.h"        //音效方案开发

#define  DUT_AUDIO_DAC_LDO_VOLT   							DACVDD_LDO_2_90V

#endif
