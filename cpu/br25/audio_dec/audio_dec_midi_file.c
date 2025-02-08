/*
 ****************************************************************
 *File : audio_dec_midi_file.c
 *Note :
 *
 ****************************************************************
 */
//////////////////////////////////////////////////////////////////////////////
#include "asm/includes.h"
#include "media/includes.h"
#include "system/includes.h"
#include "effectrs_sync.h"
#include "app_config.h"
#include "audio_config.h"
#include "audio_dec.h"
#include "app_config.h"
#include "app_main.h"
#include "MIDI_DEC_API.h"
#include "audio_dec_file.h"


#if TCFG_APP_MUSIC_EN
#if TCFG_DEC_MIDI_ENABLE
extern const int MIDI_TONE_MODE;
u32 tmark_trigger(void *priv, u8 *val, u8 len)
{
    return 0;
}

u32 melody_trigger(void *priv, u8 key, u8 vel)
{
    printf("melody key=0x%x vel=%d\r\n",key,vel);
    if(0xff==key){
        //off
    }else{
        //on
    }
    return 0;
}

u32 timDiv_trigger(void *priv)
{
    return 0;
}

u32 beat_trigger(void *priv, u8 val1/*一节多少拍*/, u8 val2/*每拍多少分音符*/)
{
    return 0;
}
/*----------------------------------------------------------------------------*/
/**@brief    midi音色文件读
   @param
   @return
   @note     内部调用
*/
/*----------------------------------------------------------------------------*/
int midi_fread(void *file, void *buf, u32 len)
{
    if (MIDI_TONE_MODE) {
        FILE *hd = (FILE *)file;
        if (hd) {
            len = fread(hd, buf, len);
        }
    }
    return len;
}
/*----------------------------------------------------------------------------*/
/**@brief    midi音色文件seek
   @param
   @return
   @note     内部调用
*/
/*----------------------------------------------------------------------------*/
int midi_fseek(void *file, u32 offset, int seek_mode)
{
    if (MIDI_TONE_MODE) {
        FILE *hd = (FILE *)file;
        if (hd) {
            fseek(hd, offset, seek_mode);
        }
    }
    return 0;
}

/*----------------------------------------------------------------------------*/
/**@brief    midi初始化函数，由midi_init调用
   @param    midi_init_info_v:midi信息
   @param    addr:音色文件句柄
   @return
   @note
*/
/*----------------------------------------------------------------------------*/
static u32 switch_info_bk;
u8 u_midi_mode=CMD_MIDI_CTRL_MODE_2;//默认
void init_midi_info_val(MIDI_INIT_STRUCT  *midi_init_info_v, u8 *addr)
{
    //midi初始化表
    midi_init_info_v->init_info.player_t = 8;
    midi_init_info_v->init_info.sample_rate = 4;
    midi_init_info_v->init_info.spi_pos = (u32)addr;
    midi_init_info_v->init_info.fread = midi_fread;
    midi_init_info_v->init_info.fseek = midi_fseek;


    //midi的模式初始化
    // midi_init_info_v->mode_info.mode = 0; //CMD_MIDI_CTRL_MODE_2;
    /* midi_init_info_v->mode_info.mode = 1;//CMD_MIDI_CTRL_MODE_2; */
	midi_init_info_v->mode_info.mode = u_midi_mode;//NO KEY ON TONE

    //midi节奏初始化
    midi_init_info_v->tempo_info.tempo_val = 1042;

    midi_init_info_v->tempo_info.decay_val = ((u16)31 << 11) | 1024;
    // midi_init_info_v->tempo_info.mute_threshold = (u16)1L << 29;
    midi_init_info_v->tempo_info.mute_threshold = (u16)1L << 26;

    //midi主轨道初始化
    midi_init_info_v->mainTrack_info.chn = 1; //把哪个轨道当成主轨道

    //midi外部音量初始化
    {
        u32 tmp_i;
        for (tmp_i = 0; tmp_i < 16; tmp_i++) {
            midi_init_info_v->vol_info.cc_vol[tmp_i] = 4096; //4096即原来的音量
        }
    }

    //midi的主轨道乐器设置
    midi_init_info_v->prog_info.prog = 0;
    midi_init_info_v->prog_info.ex_vol = 1024;
    midi_init_info_v->prog_info.replace_mode = 0;


    //midi的mark控制初始化
    midi_init_info_v->mark_info.priv = NULL; //&file_mark;
    midi_init_info_v->mark_info.mark_trigger = tmark_trigger;

    //midi的melody控制初始化
    midi_init_info_v->moledy_info.priv = NULL; //&file_melody;
    midi_init_info_v->moledy_info.melody_trigger = melody_trigger;

    //midi的小节回调控制初始化
    midi_init_info_v->tmDiv_info.priv = NULL;
    midi_init_info_v->tmDiv_info.timeDiv_trigger = timDiv_trigger;

    //midi的小拍回调控制初始化
    midi_init_info_v->beat_info.priv = NULL;
    midi_init_info_v->beat_info.beat_trigger = beat_trigger;

    //使能位控制
    // midi_init_info_v->switch_info = MELODY_PLAY_ENABLE | MELODY_ENABLE | EX_VOL_ENABLE;            //主轨道播放使能
    midi_init_info_v->switch_info = MELODY_PLAY_ENABLE | MELODY_ENABLE | EX_VOL_ENABLE |MARK_ENABLE |TIM_DIV_ENABLE|BEAT_TRIG_ENABLE;            //主轨道播放使能
    switch_info_bk = midi_init_info_v->switch_info;

    return;
}


#define U_MIDI_BIN_FILE_NAME "MIDI.bin"
FILE  *midi_file = NULL;
int midi_get_cfg_addr(u8 **addr)
{
    if (MIDI_TONE_MODE) {
    //音色文件支持在外部存储卡或者外挂flash,sdk模式使用本方式
    //获取音色文件
    FILE  *file=NULL;

    #if 0
    static char u_path[64] __attribute__((aligned(4)));
    char *logo=dev_manager_get_logo(dev_manager_find_active(1));

    memset(u_path,0,sizeof(u_path));
    if(logo)sprintf(u_path,"storage/%s/C/MIDI.bin\0",logo);
    else sprintf(u_path,"%s",SDFILE_RES_ROOT_PATH"MIDI.bin\0");

    r_printf("----------活动设备=%s path=%s\r\n",logo?logo:"null",u_path);
    file = fopen(u_path, "r");
    #else

    char **path_table[]={
        SDFILE_RES_ROOT_PATH U_MIDI_BIN_FILE_NAME,//res 区域的音色文件
        "storage/fat_nor/C/"U_MIDI_BIN_FILE_NAME,//外挂flash中的音色文件
        "storage/sd0/C/"U_MIDI_BIN_FILE_NAME,//sd卡中的音色文件
        "storage/sd1/C/"U_MIDI_BIN_FILE_NAME,//sd卡中的音色文件
        "storage/udisk0/C/"U_MIDI_BIN_FILE_NAME,//硬盘中的音色文件
        "storage/udisk1/C/"U_MIDI_BIN_FILE_NAME,//硬盘中的音色文件
    };
    for(int i=0;i<sizeof(path_table)/sizeof(path_table[0]);i++){
        file = fopen(path_table[i], "r");
        if(file){
            r_printf("open %s ok\r\n",path_table[i]);
            break;
        }else{            
            g_printf("open %s error\r\n",path_table[i]);
        }
    }
    #endif

    if (!file) {
        log_e("MIDI.bin open err\n");
        return -1;
    }
    *addr = (u8 *)file;
    midi_file = file;
    log_i("midi_file %x\n", midi_file);
    } else {
    //音色文件仅支持在内置flash
    FILE  *file = fopen(SDFILE_RES_ROOT_PATH"MIDI.bin\0", "r");
    if (!file) {
        log_e("MIDI.bin open err\n");
        return -1;
    }

    struct vfs_attr attr = {0};
    fget_attrs(file, &attr);
    *addr = (u8 *)attr.sclust;
    fclose(file);
    }

    return 0;
}

/*----------------------------------------------------------------------------*/
/**@brief    midi音色文件关闭
   @param
   @return
   @note     该函数在midi关闭时调用,该函数是弱定义函数，不可修改定义
*/
/*----------------------------------------------------------------------------*/
int midi_uninit()
{
    if (MIDI_TONE_MODE) {
        if (midi_file) {
            fclose(midi_file);
            midi_file = NULL;
        }
    }
    return 0;
}
/*----------------------------------------------------------------------------*/
/**@brief    midi初始化函数，该函数由库调用
   @param    参数返回地址
   @return   0
   @note     该函数是弱定义函数，不可修改定义
*/
/*----------------------------------------------------------------------------*/
int midi_init(void *info)
{
    u8 *cache_addr;
    if (midi_get_cfg_addr(&cache_addr)) {
        log_e("get midi addr err\n");
        return -1;
    }
    //初始化midi参数
    init_midi_info_val(info, cache_addr);  //需要外部写
    return 0;
}

/*----------------------------------------------------------------------------*/
/**@brief    midi控制函数
	@param   cmd:
		     CMD_MIDI_SET_CHN_PROG,  //更改乐器,参数结构对应 MIDI_PROG_CTRL_STRUCT
		     CMD_MIDI_CTRL_TEMPO,    //改变节奏,参数结构对应 MIDI_PLAY_CTRL_TEMPO
		     CMD_MIDI_GOON,          //one key one note的时候接着播放使用,参数为空
		     CMD_MIDI_CTRL_MODE,     //改变模式,参数结构对应 MIDI_PLAY_CTRL_MO
		     CMD_MIDI_SET_SWITCH,    //配置开关使能，要不要替换乐器，使用外部音量,参数对应 MIDI_SET_SWITCH
		     CMD_MIDI_SET_EX_VOL,    //设置外部声道音量,参数结构对应 EX_CH_VOL_PARM
   @param    priv:对应cmd的参数地址
   @return   0
   @note    midi解码控制例程
*/
/*----------------------------------------------------------------------------*/
void midi_ioctrl(u32 cmd, void *priv)
{
    struct file_dec_hdl *dec = get_file_dec_hdl();	// 文件解码句柄
    if (dec) {
        log_e("file dec NULL\n");
        return ;
    }

    int status = file_dec_get_status();
    if (status == FILE_DEC_STATUS_STOP) {
        log_w("file dec is stop\n");
        return ;
    }

    log_i("midi cmd %x", cmd);
    audio_decoder_ioctrl(&dec->file_dec.decoder, cmd, priv);
}



void *get_tone_dec_hdl();
/*----------------------------------------------------------------------------*/
/**@brief    tone midi控制函数
   @param   cmd:
		     CMD_MIDI_SET_CHN_PROG,  //更改乐器,参数结构对应 MIDI_PROG_CTRL_STRUCT
		     CMD_MIDI_CTRL_TEMPO,    //改变节奏,参数结构对应 MIDI_PLAY_CTRL_TEMPO
		     CMD_MIDI_GOON,          //one key one note的时候接着播放使用,参数为空
		     CMD_MIDI_CTRL_MODE,     //改变模式,参数结构对应 MIDI_PLAY_CTRL_MO
		     CMD_MIDI_SET_SWITCH,    //配置开关使能，要不要替换乐器，使用外部音量,参数对应 MIDI_SET_SWITCH
		     CMD_MIDI_SET_EX_VOL,    //设置外部声道音量,参数结构对应 EX_CH_VOL_PARM
   @param    priv:对应cmd的参数地址
   @return   0
   @note    tone midi解码控制例程
*/
void tone_midi_ioctrl(u32 cmd, void *priv)
{
    struct tone_dec_handle *dec = get_tone_dec_hdl();	// 文件解码句柄
    if (!dec) {
        log_e("tone file dec NULL\n");
        return ;
    }

    if (!tone_get_status()) {
        log_w("tone file dec is stop\n");
        return ;
    }

    log_i("tone midi cmd %x", cmd);
    audio_decoder_ioctrl(&dec->dec_file->dec->decoder, cmd, priv);
}

/*
 *one key one note播放命令,调一下，播一下声音
 * */
void midi_goon()
{
    tone_midi_ioctrl(CMD_MIDI_GOON, NULL);
}


/*
 *主主旋律停止回调函数
 * */
u32 melody_stop_trigger(void *priv, u8 key)
{
    printf("=====stop cb====\n");
    return 0;
}
/*
 *音乐播放mid文件时，设置主主旋律停止回调函数，并使能
 * */
void midi_set_stop_callback()
{
    EX_MELODY_STOP_STRUCT  param;
    param.priv = NULL;
    param. melody_stop_trigger = melody_stop_trigger;
    midi_ioctrl(CMD_MIDI_STOP_MELODY_TRIGGER, &param); //配置回调函数

    u32 switch_info = switch_info_bk | MELODY_STOP_ENABLE;
    midi_ioctrl(CMD_MIDI_SET_SWITCH, &switch_info); //主旋律停止回调使能
}
/*
 *提示音播放mid文件时，设置主主旋律停止回调函数，并使能
 * */
void tone_midi_set_stop_callback()
{
    EX_MELODY_STOP_STRUCT  param;
    param.priv = NULL;
    param. melody_stop_trigger = melody_stop_trigger;
    tone_midi_ioctrl(CMD_MIDI_STOP_MELODY_TRIGGER, &param); //配置回调函数

    u32 switch_info = switch_info_bk | MELODY_STOP_ENABLE;
    tone_midi_ioctrl(CMD_MIDI_SET_SWITCH, &switch_info); //主旋律停止回调使能

}


#if 0
//测试例子
void *ex_vol_test()
{
    static int val = 4096;
    EX_CH_VOL_PARM ex_vol;
    for (int test_ci = 0; test_ci < CTRL_CHANNEL_NUM; test_ci++) {
        ex_vol.cc_vol[test_ci] = val;
    }
    val -= 64;
    if (val <= 0) {
        val = 4096;
    }
    midi_ioctrl(CMD_MIDI_SET_EX_VOL, &ex_vol);
    return NULL;
}
#endif

#endif /*TCFG_DEC_MIDI_ENABLE*/
#endif /*TCFG_APP_MUSIC_EN*/


void set_callback_demo()
{
    tone_play_by_path("mnt/sdfile/res/midi.mid\0", 1);
    tone_midi_set_stop_callback();//提示音播放mid文件时，设置主主旋律停止回调函数，并使能
}

void tone_play_by_path_stop_back(char * path,bool back){
    tone_play_by_path(path,1);
    if(back)tone_midi_set_stop_callback();
}
void u_one_key_one_note_play_midi(char * path){
    u_midi_mode=CMD_MIDI_CTRL_MODE_1;
    tone_play_by_path_stop_back(path,1);
    u_midi_mode=CMD_MIDI_CTRL_MODE_2;
}