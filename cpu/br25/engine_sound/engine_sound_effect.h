#ifndef _ENGINE_SOUND_EFFECT_H_
#define _ENGINE_SOUND_EFFECT_H_

#include "carEngine_synth_h.h"
#include "engine_sound_stream.h"
#include "media/audio_stream.h"
#include "media/includes.h"
#include "asm/dac.h"
#include "app_config.h"
#include "media/mixer_cyclic.h"

extern struct audio_dac_hdl dac_hdl;

#define ENGINE_ADD_TO_MIXER     0

struct engine_sound_eff {
    struct audio_stream *stream;		// 音频流
    struct engine_sound_stream *eng_stream;
    struct carengine *c_eng;
    #if ENGINE_ADD_TO_MIXER
    struct audio_mixer_ch mix_ch;
    #else
    struct audio_dac_channel *dac;
    #endif
};
/*
 *引擎打开
 * */
void *audio_engine_sound_open();
/*
 * 点火 fileset:1
 * */
void audio_engine_sound_fileon(struct engine_sound_eff *engine, u8 fileset);
/*
 *加减油门, levelval: 1~40
 * */
void audio_engine_sound_setlevel(struct engine_sound_eff *engine, int levelval);
/*
 *引擎关闭
 * */
void audio_engine_sound_close(struct engine_sound_eff **engine);

void engine_test_demo_open();
void engine_test_demo_close();
void user_set_engine_test();
void engine_test_demo_pp();
void engine_test_demo_speed(void);
void engine_test_demo_engine_off();

#define ENGINE_SOUND_FILEON    BIT(0)
#define ENGINE_SOUND_SET_LEVEL BIT(1)
#define ENGINE_SOUND_FILEOFF    BIT(2)
#endif