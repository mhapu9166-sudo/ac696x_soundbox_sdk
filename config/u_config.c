#include "u_head.h"


#ifdef U_PA_MODE_EN
PA_INFO info_pa={//功放模块
    .en=true,
    .stream_run=false,
    .pa_index=HT_326,
    .io.mute.pro=IO_PORTG_02,
    .io.mute.mult=NO_CONFIG_PORT,
    .io.abd.pro=NO_CONFIG_PORT,
    .io.abd.mult=NO_CONFIG_PORT,
};
#endif
#ifdef U_RGB_MODE_EN
RGB_INFO info_rgb={//rgb模块
    .en=true,

    .g_number=LAMP_GROUP_ALL_1,//多少组spi rgb
    .clk_sys=192000000L,//AC695 240M AC696 192M AC701 160M
    .clk_spi=96000000L,//701 96000000L 696 60000000L 695 60000000L/80000000L(需要改库)

    .group[LAMP_GROUP_NO_1]={
        .dirve={
            .port=SPI2,
            .io.pro=IO_PORTB_07,
            .io.mult=NO_CONFIG_PORT,
            .number=12,

            .baud=5800000L,
            .code={
                .code_0=0X60,
                .code_1=0x7c,
            },
        },
        .mode={
            .Normal_table={
                // USER_RGB_MODE_NOR_10,
                // USER_RGB_MODE_NOR_11,
                // USER_RGB_MODE_NOR_12,
                // USER_RGB_MODE_NOR_13,
                // USER_RGB_MODE_NOR_14,
                USER_RGB_MODE_NOR_0,
                USER_RGB_MODE_NOR_1,
                USER_RGB_MODE_NOR_2,
                USER_RGB_MODE_NOR_3,
                USER_RGB_MODE_NOR_4,
                USER_RGB_MODE_NOR_5,
                USER_RGB_MODE_NOR_6,
                USER_RGB_MODE_NOR_7,
                USER_RGB_MODE_NOR_8,
                USER_RGB_MODE_NOR_9,
                USER_RGB_MODE_OFF,
            },
        },
    },
    .group[LAMP_GROUP_NO_2]={
        .dirve={
            .io.pro=IO_PORTB_02,
            .io.mult=NO_CONFIG_PORT,
            .number=4,

            .baud=5800000L,
            .code={
                .code_0=0X60,
                .code_1=0x7c,
            },
        },
        .mode={
            .Normal_table={
                USER_RGB_MODE_NOR_0,
                USER_RGB_MODE_NOR_1,
                USER_RGB_MODE_NOR_2,
                USER_RGB_MODE_NOR_3,
                USER_RGB_MODE_NOR_4,
                USER_RGB_MODE_NOR_5,
                USER_RGB_MODE_NOR_6,
                USER_RGB_MODE_NOR_7,
                USER_RGB_MODE_NOR_8,
                USER_RGB_MODE_NOR_9,
                USER_RGB_MODE_OFF,
            },
        },
    },

};
#endif


#if (defined(U_MIC_SERIAL_EN) || defined(U_MIC_IO_EN))
MIC_INFO info_mic={
 .en=true,
    #ifdef U_MIC_SERIAL_EN
    .serial={
        [0]={
        .en=true,
        .name=U_MIC_SERIAL_TASK_1,
        .rx={.mult=NO_CONFIG_PORT,.pro=IO_PORTA_08},
        .tx={.mult=NO_CONFIG_PORT,.pro=IO_PORTA_08},
        .baud=115200,
        .timeout=5,
        .mode=SERIAL_MODE_TASK,
        },
        [1]={
        // .en=true,
        .name=U_MIC_SERIAL_TASK_2,
        .rx={.mult=NO_CONFIG_PORT,.pro=IO_PORTA_07},
        .tx={.mult=NO_CONFIG_PORT,.pro=IO_PORTA_07},
        .baud=115200,
        .timeout=5,
        .mode=SERIAL_MODE_TASK,
        },
    },
    #endif
    #ifdef U_MIC_IO_EN
    .io={
        [0]={
        .en = true,
        .name="mic 1",
        .io.pro=IO_PORTA_07,
        .io.mult=NO_CONFIG_PORT,
        .mode=IO_CHECK_MODE_IO,
        .up_dow=IO_CHECK_UP,
        .threshold=IO_CHECK_ON_LINE_L,
        .filter_n=3,
        .time=60,
        },
        [1]={
        .en = true,
        .name="mic 2",
        .io.pro=IO_PORTA_08,
        .io.mult=NO_CONFIG_PORT,
        .mode=IO_CHECK_MODE_IO,
        .up_dow=IO_CHECK_UP,
        .threshold=IO_CHECK_ON_LINE_L,
        .filter_n=3,
        .time=70,
        },
        },
    #endif
};
#endif

#ifdef U_EFFECT_MODE_EN
EFFECT_INFO info_effect={//混响
    .en=true,
    .reset=true,
    .front_6dB_en=0,
    .mic_gain_level=8,
    //EFFECT_REVERB_PARM_MAX,//VOICE_CHANGER_MAX,
    .mode_cn=VOICE_EFFECT_REVERB_PARM_MAX,

    .level={//加减等级
        [U_EFFECT_MIC_VOL]={.level=10,.backup=10,.lmax=10,.lmin=0,},
        [U_EFFECT_ECHO]={.level=10,.backup=10,.lmax=10,.lmin=0,},
        [U_EFFECT_REVERB]={.level=10,.backup=10,.lmax=10,.lmin=0,},
    },


    #if 1
    .tool_mode_en=1,
    .mode_cn=VOICE_EFFECT_REVERB_PARM_MAX,
    .mode_table={
    {VOICE_EFFECT_REVERB_PARM_2,USER_FILE_NAME_KTV},
    {VOICE_EFFECT_REVERB_PARM_3,USER_FILE_NAME_ZhuanYe},
    {VOICE_EFFECT_REVERB_PARM_5,USER_FILE_NAME_NanBianNv},
    {VOICE_EFFECT_REVERB_PARM_4,USER_FILE_NAME_NvBianNan},
    {VOICE_EFFECT_REVERB_PARM_6,USER_FILE_NAME_WaWaYin},
    {VOICE_EFFECT_REVERB_PARM_7,USER_FILE_NAME_MoYin},
    },
    #else
    .mode_cn=VOICE_CHANGER_MODE_MAX,
    .mode_table={
    {VOICE_CHANGER_MODE_NONE},
    {VOICE_CHANGER_MODE_UNCLE},
    {VOICE_CHANGER_MODE_GODDESS},
    {VOICE_CHANGER_MODE_BABY},
    {VOICE_CHANGER_MODE_MAGIC},
    {VOICE_CHANGER_MODE_MONSTER},
    {VOICE_CHANGER_MODE_DONALD_DUCK},
    {VOICE_CHANGER_MODE_MINIONS},
    {VOICE_CHANGER_MODE_ROBOT},
    {VOICE_CHANGER_MODE_WHISPER},
    {VOICE_CHANGER_MODE_MELODY},
    {VOICE_CHANGER_MODE_FEEDBACK},
    },
    #endif
};
#endif
#ifdef U_SERIAL_MODE_EN
SERIAL_DIR_INFO info_serial[2]={
    [0]={
    .en=true,
    .name=U_UART_TASK_1,
    .rx={.mult=NO_CONFIG_PORT,.pro=IO_PORTA_08},
    .tx={.mult=NO_CONFIG_PORT,.pro=IO_PORTA_08},
    .baud=115200,
    .timeout=5,
    .mode=SERIAL_MODE_TASK,
    },
    [1]={
    .en=false,
    .name=U_UART_TASK_2,
    .rx={.mult=NO_CONFIG_PORT,.pro=IO_PORTA_08},
    .tx={.mult=NO_CONFIG_PORT,.pro=IO_PORTA_08},
    .baud=115200,
    .timeout=5,
    .mode=SERIAL_MODE_TASK,
    },
};
#endif

#ifdef U_MAINTENANCE_MODE_EN
MAINTENANCE_INFO info_maintenance_io={
    .en=true,
    .io.mult=NO_CONFIG_PORT,
    .io.pro=IO_PORTC_03,
    .off=USER_GPIO_OUT_L,
    .on=USER_GPIO_OUT_H,
};
#endif

#ifdef U_SPECTRUM_EN
SPECTRUM info_spectrum={
    .en=true,
};
#endif

#ifdef U_VBAT_MODE_EN
CHECK_VBAT_INFO info_check_vbat={
    .en=true,
    .io.mult=NO_CONFIG_PORT,
    .io.pro=IO_PORTC_05,
    .up=100,
    .dow=100,
    .sample_freq=40,
};
#endif

#ifdef U_KNOB_MODE_EN
KNOB_INFO info_knob_vol={
    // .en=true,
    .name="knob vol",
    .knob.io={
        .pro=NO_CONFIG_PORT,
        .mult=NO_CONFIG_PORT,
    },
    .scan_time=50,
};
KNOB_INFO info_knob_bass={
    // .en=true,
    .name="knob bass",
    .knob.io={
        .pro=NO_CONFIG_PORT,
        .mult=NO_CONFIG_PORT,
    },
    .scan_time=60,
};
KNOB_INFO info_knob_treble={
    // .en=true,
    .name="knob treble",
    .knob.io={
        .pro=NO_CONFIG_PORT,
        .mult=NO_CONFIG_PORT,
    },
    .scan_time=70,
};
KNOB_INFO info_knob_echo={
    // .en=true,
    .name="knob echo",
    .knob.io={
        .pro=NO_CONFIG_PORT,
        .mult=NO_CONFIG_PORT,
    },
    .scan_time=80,
};
KNOB_INFO info_knob_mic={
    // .en=true,
    .name="knob mic",
    .knob.io={
        .pro=NO_CONFIG_PORT,
        .mult=NO_CONFIG_PORT,
    },
    .scan_time=90,
};
KNOB_INFO info_knob_guitar={
    // .en=true,
    .name="knob guitar",
    .knob.io={
        .pro=NO_CONFIG_PORT,
        .mult=NO_CONFIG_PORT,
    },
    .scan_time=100,
};
#endif

#ifdef U_LINEIN_EN
LINEIN_INFO info_linein={
 .en=true,  
 .gain = 6,//0(-8dB)~19(30dB),step:2dB,level(4)=0dB
};
#endif

#ifdef U_LED_EN
LED_INFO info_led={
 .en=true,
 .io={
    .pro=IO_PORTB_05,
    .mult=IO_PORTB_07,
 },
 .off=USER_GPIO_OUT_L,
 .on=USER_GPIO_OUT_H,
 .status=U_LED_OFF,
};
#endif

