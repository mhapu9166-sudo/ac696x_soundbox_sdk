#include "engine_sound_stream.h"


#if defined(TCFG_ENGING_SOUND_CONFIG)&&TCFG_ENGING_SOUND_CONFIG
#define ENGINE_SOUND_STREAM_TASK_NAME				"eng_s"



static int engine_sound_stream_effects_run(struct engine_sound_stream *stream)
{
    int res = os_sem_pend(&stream->sem, 0);
    if (res) {
        return -1;
    }
    if (stream->release) {
        return -1;
    }
    if (stream->out.func) {
        stream->out.func(stream->out.priv);
    }
    return 0;
}


static void engine_sound_stream_task_deal(void *p)
{
    int res = 0;
    struct engine_sound_stream *stream = (struct engine_sound_stream *)p;
    stream->busy = 1;
    while (1) {
        res = engine_sound_stream_effects_run(stream);
        if (res) {
            ///等待删除线程
            stream->busy = 0;
            while (1) {
                os_time_dly(10000);
            }
        }
    }
}

void engine_sound_stream_driver(void *priv)
{
    struct engine_sound_stream *stream = priv;
    if (stream) {
        os_sem_set(&stream->sem, 0);
        os_sem_post(&stream->sem);
    }
}

struct engine_sound_stream *engine_sound_stream_creat(struct engine_sound_stream_io *out)
{
    struct engine_sound_stream *stream = zalloc(sizeof(struct engine_sound_stream));
    if (!stream) {
        return NULL;
    }
    printf("--- 1 stream = %x",stream);

    stream->out.priv = out->priv;
    stream->out.func = out->func;
    os_sem_create(&stream->sem, 0);
    int err = task_create(engine_sound_stream_task_deal, (void *)stream, ENGINE_SOUND_STREAM_TASK_NAME);
    if (err != OS_NO_ERR) {
        printf("%s creat fail %x\n", __FUNCTION__,  err);
        free(stream);
        return NULL;
    }
    return stream;
}

void engine_sound_stream_destroy(struct engine_sound_stream *stream)
{
    int err = 0;
    if (stream == NULL) {
        return ;
    }

    printf("--- 2 stream = %x",stream);


    stream->release = 1;

    os_sem_set(&stream->sem, 0);
    os_sem_post(&stream->sem);

    while (stream->busy) {
        os_time_dly(1);
    }

    err = task_kill(ENGINE_SOUND_STREAM_TASK_NAME);
    os_sem_del(&stream->sem, 0);

    local_irq_disable();
    free(stream);
    local_irq_enable();
}

#endif