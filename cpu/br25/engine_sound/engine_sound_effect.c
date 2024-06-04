#include "engine_sound_effect.h"

#if defined(TCFG_ENGING_SOUND_CONFIG)&&TCFG_ENGING_SOUND_CONFIG

/*
 *注册adc 采样值，驱动引擎声,默认使用pa10，注意与adkey 按键冲突
 * */
#define ADC_ENGINE_TEST_EN    0
#define ENGINE_DRIVER_IO     IO_PORTA_04
#define ENGINE_DRIVER_IO_CH  AD_CH_PA4

#if TCFG_ADKEY_ENABLE && ADC_ENGINE_TEST_EN
#if (TCFG_ADKEY_PORT == IO_PORTA_10) && (ENGINE_DRIVER_IO == IO_PORTA_10 )
#error "adc 通道冲突，请处理"
#endif
#endif

#define ENGINE_MAX_LEVEL    255

struct carengine {
    carEngine_synframe_context *ops;//44.1k采样率时，约56~60M mips消耗
    void *workbuf;
    struct if_decoder_io dec_io;
    int levelval;
    void *file;
    u32 sample_rate;
    u8 update;
    u8 fileset;

    u32 process_len;	// 数据流处理长度
    struct audio_stream_entry entry;	// 音频流入口
};
/*
 *engine_sound 解码输入回调
 * */
static int c_engine_input(void *priv, u32 addr, void *buf, int len, u8 type)
{
    int rlen  = 0;
    struct carengine *c_eng = (struct carengine *)priv;
    if (type == 0) {
        if (addr != (u32) - 1) {
            fseek(c_eng->file, addr, SEEK_SET);
        }
        rlen = fread(c_eng->file, buf, len);
    }

    return rlen;
}

static void engine_sound_data_process_len(struct audio_stream_entry *entry,  int len)
{
    struct carengine *c_eng = container_of(entry, struct carengine, entry);
    if (c_eng) {
        c_eng->process_len = len;
    }
}

/*
 *engine_sound 解码输出回调
 * */
static int c_engine_output(void *priv, void *data, int len)
{

    struct carengine *c_eng = (struct carengine *)priv;
    int wlen = 0;

    struct audio_data_frame frame = {0};
    frame.channel = 2;//解码默认输出2声道
    frame.sample_rate = c_eng->sample_rate;
    frame.data_len = len;
    frame.data = data;

    c_eng->process_len = 0;
    audio_stream_run(&c_eng->entry, &frame);
    wlen = c_eng->process_len;
    return wlen;
}
/*
 *engine_sound 模块打开
 * */
struct carengine *engine_sound_open(void *path)
{
    int ret = 0;
    struct carengine *c_eng = zalloc(sizeof(struct carengine));
    if (!c_eng) {
        return NULL;
    }
    c_eng->ops = get_carE_obj();
    if (!c_eng->ops) {
        free(c_eng);
        return NULL;
    }
    c_eng->workbuf = zalloc(c_eng->ops->needbuf());
    if (!c_eng->workbuf) {
        free(c_eng);
        return NULL;
    }
    c_eng->file = fopen((const char *)path, "r");
    if (!c_eng->file) {
        free(c_eng->workbuf);
        free(c_eng);
        r_f_printf("--------------------open error");
        return NULL;
    }

    /* struct vfs_attr attr = {0}; */
    /* fget_attrs(c_eng->file, &attr); */
    /* u32 sclust = attr.sclust; */
    /* char *tt= (char *)sclust;   */
    /* printf("=================== %02x, %02x\n",tt[0],tt[10]); */

    c_eng->dec_io.priv = c_eng;
    c_eng->dec_io.input = c_engine_input;
    c_eng->dec_io.output = c_engine_output;
    c_eng->ops->open(c_eng->workbuf, &c_eng->dec_io);
    c_eng->ops->set_maxlevel(c_eng->workbuf, ENGINE_MAX_LEVEL);//open 后设置最大的等级
    c_eng->sample_rate = c_eng->ops->get_sr(c_eng->workbuf);
    printf("---------- sample_rate = %d",c_eng->sample_rate);
    c_eng->entry.data_process_len = engine_sound_data_process_len;


    c_eng->update = 0;
    c_eng->levelval = 0;
    return c_eng;
}
/*
 *engine_sound 模块运行处理
 * */
int engine_sound_run(void *priv)
{
    struct carengine *c_eng = (struct carengine *)priv;
    if (!c_eng || !c_eng->workbuf) {
        return -1;
    }
    // putchar('1');
    c_eng->ops->run(c_eng->workbuf);

    if (c_eng->update & ENGINE_SOUND_SET_LEVEL) {
        c_eng->update &= ~ENGINE_SOUND_SET_LEVEL;
        c_eng->ops->setLevel(c_eng->workbuf, c_eng->levelval);
    }

    if (c_eng->update & ENGINE_SOUND_FILEON) {
        c_eng->update &= ~ENGINE_SOUND_FILEON;
        c_eng->ops->FireON(c_eng->workbuf);
    }
    
    if (c_eng->update & ENGINE_SOUND_FILEOFF) {
        c_eng->update &= ~ENGINE_SOUND_FILEOFF;
        c_eng->ops->FireOff(c_eng->workbuf);
    }



    return 0;
}
/*
 *engine_sound 模块关闭
 * */
void engine_sound_close(struct carengine *c_eng)
{
    if (c_eng) {
        if(c_eng->file) {
            fclose(c_eng->file);
        }
        if (c_eng->workbuf) {
            free(c_eng->workbuf);
            c_eng->workbuf = NULL;
        }
        free(c_eng);
        c_eng = NULL;
    }
}



static void audio_engine_stream_resume(void *p)
{
    struct engine_sound_eff *engine = (struct engine_sound_eff *)p;
    /* engine_sound_stream_driver(engine->eng_stream); */
    /* putchar('r'); */
}

#if ADC_ENGINE_TEST_EN
struct engine_sound_eff *engine_test = NULL;
u16 timer_tt = 0;
#endif

/*
 *引擎打开
 * */
void *audio_engine_sound_open(u8 *path)
{

// #if ADC_ENGINE_TEST_EN
//     if (engine_test) {
//         audio_engine_sound_close(engine_test);
//         engine_test = NULL;
//     }
// #endif
    struct engine_sound_eff *engine = zalloc(sizeof(struct engine_sound_eff));
    if (!engine) {
        return NULL;
    }
    log_d("=====path %s\n", path);
    engine->c_eng = engine_sound_open(path);
    if (!engine->c_eng) {
        free(engine);
        return NULL;
    }

#if ENGINE_ADD_TO_MIXER
    extern struct audio_mixer mixer;
    struct audio_mixer *p_mixer = &mixer;
    if(!p_mixer) {
        printf("error !!!!");
        return NULL;
    }
    // 设置叠加功能
    audio_mixer_ch_open_head(&engine->mix_ch, p_mixer);
    // audio_mixer_ch_set_no_wait(&engine->mix_ch, 1, 10); // 超时自动丢数
    // audio_mixer_ch_set_sample_rate(&engine->mix_ch,engine->c_eng->sample_rate);
    audio_mixer_ch_set_src(&engine->mix_ch,1,0);
    // if ((engine->c_eng->sample_rate == audio_mixer_get_sample_rate(p_mixer)) && (AUDIO_OUTPUT_WAY == AUDIO_OUTPUT_WAY_DAC)) {
    // } else {
    //     audio_mixer_ch_follow_resample_enable(&engine->mix_ch, dec, audio_linein_input_sample_rate);
    // }
#else
    engine->dac = (struct audio_dac_channel *)zalloc(sizeof(struct audio_dac_channel));
    if (engine->dac) {
        audio_dac_new_channel(&dac_hdl, engine->dac);
        struct audio_dac_channel_attr attr;
        audio_dac_channel_get_attr(engine->dac, &attr);
        attr.delay_time = 10;
        attr.write_mode = WRITE_MODE_BLOCK;
        audio_dac_channel_set_attr(engine->dac, &attr);
    }
#endif

    struct audio_stream_entry *entries[16] = {NULL};
    u8 entry_cnt = 0;
    entries[entry_cnt++] = &engine->c_eng->entry;
#if ENGINE_ADD_TO_MIXER
    if(&engine->mix_ch) {
        printf("engine->mix_ch=%x",&engine->mix_ch);
        entries[entry_cnt++] = &engine->mix_ch.entry;
    }
#else
    if (engine->dac) {
        entries[entry_cnt++] = &engine->dac->entry;
    }
#endif
    engine->stream = audio_stream_open(engine, audio_engine_stream_resume);
    audio_stream_add_list(engine->stream, entries, entry_cnt);


    struct engine_sound_stream_io  out = {0};
    out.priv = engine->c_eng;
    out.func = engine_sound_run;
    engine->eng_stream = engine_sound_stream_creat(&out);
    if (!engine->eng_stream) {
        engine_sound_close(engine->c_eng);
        free(engine);
        return NULL;
    }
    u8 active_step_ms = (320 * 1000 / engine->c_eng->sample_rate) - 1; //解码每次输出320对点
    log_d("active_step_ms %d\n", active_step_ms);
    active_step_ms = 1;//引擎解码的激活时间加快，避免出现卡顿问题
    engine->eng_stream->timer = sys_s_hi_timer_add(engine->eng_stream, engine_sound_stream_driver, active_step_ms);

#if ADC_ENGINE_TEST_EN
    void test_adc_engine(void *p);
    gpio_set_die(ENGINE_DRIVER_IO, 0);
    gpio_set_direction(ENGINE_DRIVER_IO, 1);
    gpio_set_pull_down(ENGINE_DRIVER_IO, 0);
    gpio_set_pull_up(ENGINE_DRIVER_IO, 1);
    adc_add_sample_ch(ENGINE_DRIVER_IO_CH);
    adc_set_sample_freq(AD_CH_LDOREF, 2);

    // audio_engine_sound_fileon(engine, 1);//点火
    timer_tt = sys_timer_add(engine, test_adc_engine, 10);//加减油门检测

    // engine_test = engine;
#endif
    log_d("engine open succ\n");
    clock_add_set(ENGINE_SOUND_CLK);
    return engine;

}

/*
 *引擎测试
 * */
void test_adc_engine(void *p)
{
    struct engine_sound_eff *engine = p;
    static u8 level = 0;
    static u8 pre_level;
#if 0
    printf("level %d\n", level);
    audio_engine_sound_setlevel(engine, level++);
    if (level > 40) {
        level = 0;
    }
#else
    level = adc_get_value(ENGINE_DRIVER_IO_CH) / ENGINE_MAX_LEVEL; //等级由ENGINE_MAX_LEVEL决定
    /* printf("level %d\n", level); */
    if (level != pre_level) {
        audio_engine_sound_setlevel(engine, level);
    }
    pre_level = level;
#endif
}
/*
 * 点火 fileset:1
 * */
void audio_engine_sound_fileon(struct engine_sound_eff *engine, u8 fileset)
{
    if (!engine) {
        return;
    }
    struct carengine *c_eng = engine->c_eng;
    if (c_eng) {
        c_eng->update |= ENGINE_SOUND_FILEON;
    }
}
/*
 * 熄火
 * */
void audio_engine_sound_fileoff(struct engine_sound_eff *engine, u8 fileset)
{
    if (!engine) {
        return;
    }
    struct carengine *c_eng = engine->c_eng;
    if (c_eng) {
        c_eng->update |= ENGINE_SOUND_FILEOFF;
    }
}
/*
 *加减油门, levelval:
 * */
void audio_engine_sound_setlevel(struct engine_sound_eff *engine, int levelval)
{
    if (!engine) {
        return;
    }
    struct carengine *c_eng = engine->c_eng;
    if (c_eng) {
        c_eng->levelval = levelval;
        c_eng->update |= ENGINE_SOUND_SET_LEVEL;
    }
}


/*
 *油门level更新过度速度调整
 * */
static void audio_engine_sound_setlevel_speed(struct engine_sound_eff *engine, int speed)
{
    //0是最慢，最快的话，有效范围是0到(maxlevel+3),超过最大值效果就等于最大值
    if(!engine) {
        return ;
    }
    struct carengine *c_eng = engine->c_eng;
    if (c_eng) {
        printf("set speed = %d",speed);
        c_eng->ops->set_level_speedup(c_eng->workbuf,speed);
    }
}


/*
 *引擎关闭
 * */
void audio_engine_sound_close(struct engine_sound_eff **engine)
{
    if (engine) {
#if ADC_ENGINE_TEST_EN
        if (timer_tt) {
            sys_timer_del(timer_tt);
            timer_tt = 0;
        }
#endif
    struct engine_sound_eff * _engine = *engine;
        if (_engine->eng_stream) {
            if (_engine->eng_stream->timer) {
                sys_s_hi_timer_del(_engine->eng_stream->timer);
                _engine->eng_stream->timer = 0;
            }
            engine_sound_stream_destroy(_engine->eng_stream);
            _engine->eng_stream = NULL;
        }

        if(_engine->c_eng) {
            if(&_engine->c_eng->entry) {
                printf("engine->c_eng->entry = %x\n",_engine->c_eng->entry);
                audio_stream_del_entry(&_engine->c_eng->entry);
            }
        }
#if ENGINE_ADD_TO_MIXER
        audio_mixer_ch_close(&_engine->mix_ch);
#else

        if (_engine->dac) {
            audio_stream_del_entry(&_engine->dac->entry);
            audio_dac_free_channel(_engine->dac);
            free(_engine->dac);
            _engine->dac = NULL;
        }
#endif

        if (_engine->c_eng) {
            engine_sound_close(_engine->c_eng);
            _engine->c_eng = NULL;
        }


        if (_engine->stream) {
            audio_stream_close(_engine->stream);
            _engine->stream = NULL;
        }

        free(_engine);
        clock_remove(ENGINE_SOUND_CLK);
    }
}


//应用例子示意：
//打开
struct engine_sound_eff *engine = NULL;
bool gEngine_onoff_flag = false;
void engine_test_demo_open()
{
    if(!gEngine_onoff_flag) {
        u8 *file_path = NULL;
        #if TCFG_NORFLASH_DEV_ENABLE
            // file_path =  "storage/res_nor/C/carEgine.Sound";
            file_path =  "storage/fat_nor/C/1.so";
        #else
            file_path =  SDFILE_RES_ROOT_PATH"out.Sound";
        #endif

#if 0//for test
    static u8 tar = 0;
    file_path = "storage/res_nor/C/carEgine.Sound";//无法打开长名
    if (tar == 1) {
        file_path = "storage/res_nor/C/ET.Sound";
    } else if (tar == 2) {
        file_path = "storage/res_nor/C/Char.Sound";
    } else if (tar == 3) {
        file_path = "storage/res_nor/C/P4S3.Sound";
    }
    tar++;
    if (tar > 3) {
        tar = 0;
    }
#endif

#if TCFG_NORFLASH_DEV_ENABLE//for test
    static u8 tar = 0;
    file_path = "storage/fat_nor/C/1.so";//无法打开长名
    if (tar == 1) {
        file_path = "storage/fat_nor/C/2.so";
    } else if (tar == 2) {
        file_path = "storage/fat_nor/C/3.so";
    } else if (tar == 3) {
        file_path = "storage/fat_nor/C/4.so";
    }
    tar++;
    if (tar > 3) {
        tar = 0;
    }
#endif
        engine = audio_engine_sound_open(file_path);
        //点火
        if (engine){
            audio_engine_sound_fileon(engine, 1);
            audio_engine_sound_setlevel(engine, 20);
        }
        gEngine_onoff_flag = true;
    }
}
void engine_test_demo_close()
{
    if (engine){
        audio_engine_sound_close(&engine);
        engine = NULL;
        gEngine_onoff_flag = false;
    }
}

void engine_test_demo_engine_off()
{
    if (engine){
        audio_engine_sound_setlevel(engine, 0);
        audio_engine_sound_fileoff(engine,1);
    }
}


void engine_test_demo_pp()
{
    if(engine) {
            static bool gEngine_pp_flag = false;
            if(gEngine_onoff_flag) {
                if(!gEngine_pp_flag) {
                    gEngine_pp_flag = true;
                    #if ENGINE_ADD_TO_MIXER
                    if(&engine->mix_ch) {
                        audio_mixer_ch_pause(&engine->mix_ch,gEngine_pp_flag);
                        audio_engine_sound_fileon(engine, 0);
                    }
                    #else
                    if(engine->dac) {
                        audio_dac_channel_set_pause(engine->dac,gEngine_pp_flag);
                    }
                    #endif
                } else {
                    gEngine_pp_flag = false;
                    #if ENGINE_ADD_TO_MIXER
                    if(&engine->mix_ch) {
                        audio_engine_sound_fileon(engine, 1);
                        audio_mixer_ch_pause(&engine->mix_ch,gEngine_pp_flag);
                    }
                    #else
                    if(engine->dac) {
                        audio_dac_channel_set_pause(engine->dac,gEngine_pp_flag);
                    }
                    #endif
                }
            }
    }
}

void user_set_engine_test(void)
{
    #if 0
    if (engine){
        static int Engine_level = 0;
        audio_engine_sound_setlevel(engine, Engine_level);
        Engine_level++;
        if(Engine_level > ENGINE_MAX_LEVEL) {
            Engine_level = 0;
        }
        printf("Engine_level = %d\n",Engine_level);
    }
    #else
    if (engine) {
        static bool flag = false;
        if(!flag) {
            audio_engine_sound_setlevel(engine, 0);
            printf("Engine_level = 0\n");
        } else {
            audio_engine_sound_setlevel(engine, ENGINE_MAX_LEVEL);
            printf("Engine_level = ENGINE_MAX_LEVEL\n");
        }
        flag = !flag;
    }
    #endif
}


void engine_test_demo_speed(void)
{
    if (engine) {
        //ENGINE_MAX_LEVEL
        static bool flag = false;
        if(!flag) {
            audio_engine_sound_setlevel_speed(engine,0);
            printf("Engine_speed = 0\n");
        } else {
            audio_engine_sound_setlevel_speed(engine,ENGINE_MAX_LEVEL+3);
            printf("Engine_speed = max\n");
        }
        flag = !flag;
    }
}

#endif

