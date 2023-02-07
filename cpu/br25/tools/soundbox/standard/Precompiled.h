#ifndef  __U_INFO_MACRO_H__
#define  __U_INFO_MACRO_H__

#ifndef NO_CONFIG_PORT
#define NO_CONFIG_PORT						(-1)
#endif

#ifndef U_ERROR
#define U_ERROR						(-1)
#endif

#ifndef ENABLE
#define ENABLE 1
#endif
#ifndef DISABLE
#define DISABLE 0
#endif


#define IO_CHECK_MODE_AD    1//AD检测
#define IO_CHECK_MODE_IO    0//IO检测
#define IO_CHECK_UP         1//上拉检测
#define IO_CHECK_DOW        -1//下拉检测


/****************************project********************************/
#define POWER_SUPPLY                         0//电源
#define AMPLIFLER                            1//功放
#define LAMP                                 2//灯光
#define EFFECT                               3//音效
#define KNOB_VOL                             4//系统音量旋钮
#define KNOB_BASS                            5//低音旋钮
#define KNOB_TREBLE                          6//高音旋钮
#define KNOB_ECHO                            7//混响旋钮
#define KNOB_MIC                             8//mic音量旋钮
#define KNOB_GUITAR                          9//吉他音量旋钮


/**************************parameter*********************************/

/*********AMPLIFLER******/
#define LTK_5313                0
#define LTK_5302                1
#define LTK_5325                2
#define LTK_5328                3
#define MIX_2018                4
#define MIX_2917                5
#define CS_83705                6
#define HT_4831                 7
#define HT_4832                 8
#define PA_DRIVE_MAX            9

/*********LAMP***********/
/***MODE_SPE****/
#define USER_RGB_MODE_MIX               0   //模式最小值
#define USER_RGB_MODE_OFF               1   //关灯
#define USER_RGB_MODE_POWER_OFF         2   //关机模式 根据不同灯板配置 调用对应的显示    
#define USER_RGB_MODE_POWER_ON          3   //开机模式 根据不同灯板配置 调用对应的显示
#define USER_RGB_MODE_VOL               4   //音量显示
#define USER_RGB_MODE_BASS              5   //bass
/***MODE_NOR****/
#define USER_RGB_MODE_NOR_0             6   //用户模式0
#define USER_RGB_MODE_NOR_1             7   //用户模式1
#define USER_RGB_MODE_NOR_2             8   //用户模式2
#define USER_RGB_MODE_NOR_3             9   //用户模式3
#define USER_RGB_MODE_NOR_4             10  //用户模式4
#define USER_RGB_MODE_NOR_5             11  //用户模式5
#define USER_RGB_MODE_NOR_6             12  //用户模式6
#define USER_RGB_MODE_NOR_7             13  //用户模式7
#define USER_RGB_MODE_NOR_8             14  //用户模式8
#define USER_RGB_MODE_NOR_9             15  //用户模式9

#define USER_RGB_MODE_MAX               16  //模式最大值

/*********EFFECT***********/
//701n MIC LEVEL 0(-8dB)~19(30dB)
#define MIC_LEVEL_MIX                   0//-8dB
#define MIC_LEVEL_MAX                   19//30dB

/************ 两种 模式切换 1.程序固定参数的模式切换 2.外部配置效果模式的切换****************
 * 两种切换接口不一样 需要程序修改
*/

//程序固定参数模式 TOOL_MODE配置为0
#define VOICE_CHANGER_MODE_NONE         0 //原声
#define VOICE_CHANGER_MODE_UNCLE        1 //大叔
#define VOICE_CHANGER_MODE_GODDESS      2 //女神
#define VOICE_CHANGER_MODE_BABY         3 //娃娃音
#define VOICE_CHANGER_MODE_MAGIC        4 //魔音女声
#define VOICE_CHANGER_MODE_MONSTER      5 //怪兽音
#define VOICE_CHANGER_MODE_DONALD_DUCK  6 //唐老鸭
#define VOICE_CHANGER_MODE_MINIONS      7 //小黄人
#define VOICE_CHANGER_MODE_ROBOT        8 //机器音
#define VOICE_CHANGER_MODE_WHISPER      9 //气音
#define VOICE_CHANGER_MODE_MELODY       10//固定旋律音
#define VOICE_CHANGER_MODE_FEEDBACK     11//调制音
#define VOICE_CHANGER_MODE_MAX          12//MAX

//多少种外部配置效果 TOOL_MODE配置为1
#define VOICE_EFFECT_REVERB_PARM_KTV            0
#define VOICE_EFFECT_REVERB_PARM_POP            1
#define VOICE_EFFECT_REVERB_PARM_qingrou        2
#define VOICE_EFFECT_REVERB_PARM_SUPER_REVERB   3
#define VOICE_EFFECT_REVERB_PARM_SONG           4
#define VOICE_EFFECT_REVERB_PARM_MAX            5//MAX

#endif