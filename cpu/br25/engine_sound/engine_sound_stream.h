#ifndef _ENGINE_SOUND_STREAM_H_
#define _ENGINE_SOUND_STREAM_H_

#include "app_config.h"
#include "system/includes.h"
#include "audio_config.h"
#include "asm/dac.h"
#include "media/includes.h"
#include "media/pcm_decoder.h"
#include "audio_dec.h"


struct engine_sound_stream_io {
    void *priv;
    int (*func)(void *priv);
};


struct engine_sound_stream {
    struct engine_sound_stream_io out;
    OS_SEM sem;
    volatile u8 busy;
    volatile u8	release;
    u16 timer;
};


struct engine_sound_stream *engine_sound_stream_creat(struct engine_sound_stream_io *out);
void engine_sound_stream_destroy(struct engine_sound_stream *stream);
void engine_sound_stream_driver(void *priv);

#endif