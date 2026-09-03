#include "mic_stream.h"
#include "app_config.h"
#include "system/includes.h"
#include "audio_splicing.h"
#include "audio_config.h"
#include "asm/dac.h"
#include "audio_enc.h"
#include "audio_dec.h"
#include "media/includes.h"
#include "application/audio_dig_vol.h"
#include "media/pcm_decoder.h"
#include "audio_link.h"
#include "audio_iis.h"
#include "asm/iis.h"
#if TCFG_IIS_INPUT_EN
#include "Resample_api.h"
#include "circular_buf.h"
#include "audio_track.h"
#endif

#if (TCFG_MIC_EFFECT_ENABLE)

#define MIC_STREAM_TASK_NAME				"mic_stream"

#ifdef SUPPORT_MS_EXTENSIONS
//#pragma bss_seg(".audio_mic_stream_bss")
//#pragma data_seg(".audio_mic_stream_data")
#pragma const_seg(".audio_mic_stream_const")
#pragma code_seg(".audio_mic_stream_code")
#endif

struct __mic_stream  * G_stream = NULL;
static struct __mic_stream *mic = NULL;
#define __this mic

#define MIC_SIZEOF_ALIN(var,al)     ((((var)+(al)-1)/(al))*(al))

/* extern struct audio_dac_hdl dac_hdl; */
/* extern struct audio_mixer mixer; */

/*----------------------------------------------------------------------------*/
/**@brief    唤醒mic数据处理任务
  @param
  @return
  @note
  */
/*----------------------------------------------------------------------------*/
void mic_stream_adc_resume(void *priv)
{
    struct __mic_stream *stream = (struct __mic_stream *)priv;
    if (stream != NULL && (stream->release == 0)) {
        os_sem_set(&stream->sem, 0);
        os_sem_post(&stream->sem);
    }
}

const s16 tsin_48k[48] = {
    0, 2139, 4240, 6270, 8192, 9974, 11585, 12998,
    14189, 15137, 15826, 16244, 16384, 16244, 15826, 15137,
    14189, 12998, 11585, 9974, 8192, 6270, 4240, 2139,
    0, -2139, -4240, -6270, -8192, -9974, -11585, -12998,
    -14189, -15137, -15826, -16244, -16384, -16244, -15826, -15137,
    -14189, -12998, -11585, -9974, -8192, -6270, -4240, -2139
};

static int get_sine_data(u16 *s_cnt, s16 *data, u16 points, u8 ch)
{
    while (points--) {
        if (*s_cnt >= 48) {
            *s_cnt = 0;
        }
        *data++ = tsin_48k[*s_cnt]/2;
        if (ch == 2) {
            *data++ = tsin_48k[*s_cnt]/2;
        }
        (*s_cnt)++;
    }
    return 0;
}

static u16 user_cnt;

#if TCFG_IIS_INPUT_EN

/*----------------------------------------------------------------------------*/
/* IIS从机输入 时钟漂移补偿 (参考 wireless_mic_sdk duplex_earphone.c 的 sw_src_api->run 做法)
   IIS中断接收(iis_output_to_buf) → 输入cbuf(原始) → mic_stream取数处SRC变采样 → 变长直接送effect链→DAC
   目的: 上位机IIS时钟与696的44100 DAC时钟存在ppm漂移, 下发数据量跟不上DAC消耗导致DAC播空;
   做法: 用 audio_local_sample_track 精确测量上位机实际采样率(≈44040), 作为SRC输入率, 输出固定44100。*/
/*----------------------------------------------------------------------------*/
#define IIS_IN_RAW_CBUF_SIZE     (4 * 1024)                        /* 输入cbuf: ISR写入的原始mono数据 */
#define IIS_IN_SRC_DIFF_MAX      (500)                             /* 实测输入率合法范围 ±500Hz */
#define IIS_IN_SRC_OUT_POINTS    (IIS_IN_RAW_CBUF_SIZE / 2 + 128)  /* SRC输出staging最大mono点数 */
#define IIS_IN_SRC_DBG            1                                /* 诊断开关: 打印放在feed之后, 不延迟喂DAC(详见mic_stream_effects_run尾部) */

static cbuffer_t     iis_in_raw_cbuf;       /* ISR → 此cbuf(原始mono, 上位机时钟) */
static u8           *iis_in_raw_buf;
static s16          *iis_in_src_in;         /* SRC输入staging(从输入cbuf读出的原始数据) */
static s16          *iis_in_src_out;        /* SRC输出staging(直接喂effect链) */
static RS_STUCT_API *iis_in_src_api;
static u8           *iis_in_src_work;       /* SRC内部运算buf(need_buf) */
static s32           iis_in_src_sr;         /* 当前上报给SRC的输入采样率(=实测上位机率) */
static s32           iis_in_src_sr_applied; /* 已生效的SRC输入率(只有变化才set_sr, 避免反复重置SRC相位) */
static s32           iis_in_src_sr_top;
static s32           iis_in_src_sr_bot;
static void         *iis_in_track;          /* 上位机采样率精确测量句柄 */

/* mic_effect.c: 读DAC通道cfifo水位做时钟漂移诊断 */
extern void mic_effect_get_dac_fill_info(int *ch_unread, int *ch_max, int *main_unread, int *main_size);

static int iis_in_src_cbuf_init(struct __mic_stream *stream)
{
    iis_in_raw_buf  = zalloc(IIS_IN_RAW_CBUF_SIZE);
    iis_in_src_in   = zalloc(IIS_IN_RAW_CBUF_SIZE);
    iis_in_src_out  = zalloc(IIS_IN_SRC_OUT_POINTS * 2);
    iis_in_src_api  = get_rs16_context();
    iis_in_src_work = (iis_in_src_api) ? zalloc(iis_in_src_api->need_buf()) : NULL;
    if (!iis_in_raw_buf || !iis_in_src_in || !iis_in_src_out || !iis_in_src_api || !iis_in_src_work) {
        return -1;
    }
    cbuf_init(&iis_in_raw_cbuf, iis_in_raw_buf, IIS_IN_RAW_CBUF_SIZE);

    RS_PARA_STRUCT rs_para;
    rs_para.nch = 1;                                    /* IIS输入已转mono */
    rs_para.new_insample  = stream->parm->sample_rate;  /* 44100 上位机标称 */
    rs_para.new_outsample = stream->parm->sample_rate;  /* 44100 DAC时钟 */
    iis_in_src_api->open(iis_in_src_work, &rs_para);

    iis_in_src_sr     = rs_para.new_insample;
    iis_in_src_sr_applied = rs_para.new_insample;
    iis_in_src_sr_top = rs_para.new_insample + IIS_IN_SRC_DIFF_MAX;
    iis_in_src_sr_bot = rs_para.new_insample - IIS_IN_SRC_DIFF_MAX;

    iis_in_track = audio_local_sample_track_open(1, rs_para.new_insample, 1000);

    printf("iis in src ok: in=%d out=%d range[%d~%d] track=%p\n",
           rs_para.new_insample, rs_para.new_outsample, iis_in_src_sr_bot, iis_in_src_sr_top, iis_in_track);
    return 0;
}

static void iis_in_src_cbuf_exit(void)
{
    if (iis_in_track)    { audio_local_sample_track_close(iis_in_track); iis_in_track = NULL; }
    if (iis_in_src_out)  { free(iis_in_src_out);  iis_in_src_out = NULL; }
    if (iis_in_src_in)   { free(iis_in_src_in);   iis_in_src_in = NULL; }
    iis_in_src_api = NULL;
    if (iis_in_src_work) { free(iis_in_src_work); iis_in_src_work = NULL; }
    if (iis_in_raw_buf)  { free(iis_in_raw_buf);  iis_in_raw_buf = NULL; }
}

#endif // TCFG_IIS_INPUT_EN

/*----------------------------------------------------------------------------*/
/**@brief    mic数据处理函数
   @param
   @return
   @note
*/
/*----------------------------------------------------------------------------*/

static int mic_stream_effects_run(struct __mic_stream *stream)
{
    int res = os_sem_pend(&stream->sem, 0);
    if (res) {
        return -1;
    }
    if (stream->release) {
        return -1;
    }
#if (1 && TCFG_IIS_INPUT_EN)
    s16 *out_buf = iis_in_src_out;
    int out_bytes = 0;

    /* 1. 用实测上位机采样率作为SRC输入率(输出固定44100), 补偿时钟漂移.
         只有实测率变化时才set_sr: 每个节拍都set_sr若内部会重建滤波器/重置相位, 会造成周期性杂音 */
    if (iis_in_track && iis_in_src_api && iis_in_src_work) {
        int meas = audio_local_sample_track_rate(iis_in_track);
        if (meas >= iis_in_src_sr_bot && meas <= iis_in_src_sr_top) {
            iis_in_src_sr = meas;
            int cu = -1, cm = -1, mu = -1, ms = -1;
            mic_effect_get_dac_fill_info(&cu, &cm, &mu, &ms);
            if(cu < cm/2) {
                iis_in_src_sr -= 30;   /* DAC通道cfifo水位过低, 上位机时钟偏慢 */
            } else if(cu > cm*3/4) {
                iis_in_src_sr += 30;   /* DAC通道cfifo水位过高, 上位机时钟偏快 */
            }
        }
        if (iis_in_src_sr != iis_in_src_sr_applied) {
            iis_in_src_api->set_sr(iis_in_src_work, iis_in_src_sr);
            iis_in_src_sr_applied = iis_in_src_sr;
        }
    }

    /* 2. 取数: 从输入cbuf读出全部原始mono数据(变长) */
    int raw_len = cbuf_get_data_len(&iis_in_raw_cbuf);
    int rlen = cbuf_read(&iis_in_raw_cbuf, iis_in_src_in, raw_len);

    if (rlen > 0 && iis_in_src_api && iis_in_src_work) {
        /* 3. 变采样: 上位机时钟 → DAC时钟(44100), 输出变长 */
        int in_points  = rlen >> 1;
        int out_points = iis_in_src_api->run(iis_in_src_work, iis_in_src_in, in_points, iis_in_src_out);
        if (out_points > IIS_IN_SRC_OUT_POINTS) {
            out_points = IIS_IN_SRC_OUT_POINTS;   /* 极端情况保护, 理论不会触发 */
        }
        out_bytes = out_points << 1;
    }

    /* 4. 送effect链: 变长; 无数据时补静音(保护DAC播空: 补静音而非杂音) */
    if (out_bytes == 0) {
        int need = stream->parm->point_unit * 2;   /* 512字节 = 256 mono 样点 */
        memset((u8 *)iis_in_src_out, 0, need);
        out_bytes = need;
    }

#if IIS_IN_SRC_DBG
    {
        static u32 iis_dbg_cnt = 0;   /* 每172个节拍≈1秒 */
        static u32 iis_in_sum  = 0;   /* 本窗口SRC输入mono总点数 */
        static u32 iis_out_sum = 0;   /* 本窗口SRC输出mono总点数 */
        iis_in_sum  += (rlen >> 1);
        iis_out_sum += (out_bytes >> 1);
        if ((++iis_dbg_cnt % 172) == 0) {
            int cu = -1, cm = -1, mu = -1, ms = -1;
            mic_effect_get_dac_fill_info(&cu, &cm, &mu, &ms);
            printf("[IIS-SRC] win_in=%d win_out=%d sr=%d  dac_ch=%d/%d main=%d/%d\n",
                   iis_in_sum, iis_out_sum, iis_in_src_sr, cu, cm, mu, ms);
            iis_in_sum  = 0;
            iis_out_sum = 0;
        }
    }
#endif

    if (stream->out.func) {
        stream->out.func(stream->out.priv, out_buf, NULL, out_bytes, out_bytes * 2);
    }
#else
    s16 *read_buf = (s16 *)(stream->adc_buf);
    if (stream->out.func) {
        stream->out.func(stream->out.priv, read_buf, NULL, stream->parm->point_unit * 2, stream->parm->point_unit * 2 * 2);
    }
#endif

    return 0;
}
/*----------------------------------------------------------------------------*/
/**@brief    mic数据处理任务
   @param
   @return
   @note
*/
/*----------------------------------------------------------------------------*/
static void mic_stream_task_deal(void *p)
{
    int res = 0;
    struct __mic_stream *stream = (struct __mic_stream *)p;
    stream->busy = 1;
    while (1) {
        res = mic_stream_effects_run(stream);
        if (res) {
            ///等待删除线程
            stream->busy = 0;
            while (1) {
                os_time_dly(10000);
            }
        }
    }
}
/*----------------------------------------------------------------------------*/
/**@brief    创建mic数据流
   @param
   @return
   @note
*/
/*----------------------------------------------------------------------------*/
struct __mic_stream *mic_stream_creat(struct __mic_stream_parm *parm)
{
    int err = 0;
    struct __mic_stream_parm *p = parm;
    if (parm == NULL) {
        printf("%s parm err\n", __FUNCTION__);
        return NULL;
    }
    printf("p->dac_delay = %d\n", p->dac_delay);
    printf("p->point_unit = %d\n", p->point_unit);
    printf("p->sample_rate = %d\n", p->sample_rate);

    u32 offset = 0;
    u32 buf_size = MIC_SIZEOF_ALIN(sizeof(struct __mic_stream), 4);

    u8 *buf = zalloc(buf_size);
    if (buf == NULL) {
        return NULL;
    }

    struct __mic_stream *stream = (struct __mic_stream *)buf;
    offset += MIC_SIZEOF_ALIN(sizeof(struct __mic_stream), 4);

    stream->parm = p;
#if TCFG_IIS_INPUT_EN
    if (iis_in_src_cbuf_init(stream) != 0) {
        printf("%s iis src cbuf init fail\n", __FUNCTION__);
        free(stream);
        return NULL;
    }
#endif
    os_sem_create(&stream->sem, 0);
    err = task_create(mic_stream_task_deal, (void *)stream, MIC_STREAM_TASK_NAME);
    if (err != OS_NO_ERR) {
        printf("%s creat fail %x\n", __FUNCTION__,  err);
#if TCFG_IIS_INPUT_EN
        iis_in_src_cbuf_exit();
#endif
        free(stream);
        return NULL;
    }

    local_irq_disable();
    __this = stream;
    local_irq_enable();

    printf("mic stream creat ok\n");
    return stream;
}
/*----------------------------------------------------------------------------*/
/**@brief    设置mic处理函数的回调处理
   @param
   @return
   @note
*/
/*----------------------------------------------------------------------------*/
void mic_stream_set_output(struct __mic_stream  *stream, void *priv, u32(*func)(void *priv, void *in, void *out, u32 inlen, u32 outlen))
{
    if (stream) {
        stream->out.priv = priv;
        stream->out.func = func;
    }
}

/*----------------------------------------------------------------------------*/
/**@brief    mic中断数据输出回调函数
   @param
   @return
   @note
*/
/*----------------------------------------------------------------------------*/
static void adc_output_to_buf(void *priv, s16 *data, int len)
{
    struct __mic_stream *stream = (struct __mic_stream *)priv;
    int wlen = 0;
    if (stream != NULL && (stream->release == 0)) {
        stream->adc_buf = data;
        stream->adc_buf_len = len;
        os_sem_set(&stream->sem, 0);
        os_sem_post(&stream->sem);
    }
}

static volatile int total_sample = 0;
static void user_cal_total_recv_sample_1s(void *priv)
{
    int tmp = total_sample;
    total_sample = 0;
    printf("1s total_sample = %d\n", tmp);
}

#if TCFG_IIS_INPUT_EN

/* IIS中断接收回调: 计数 + 正弦注入 + 转mono 后写入输入cbuf, 变采样在取数处做 */
void iis_output_to_buf(u8 ch, s16 *data, u16 len)
{
    total_sample += len / 4;
    if (iis_in_track) {
        audio_local_sample_track_in_period(iis_in_track, len >> 2);
    }
    // get_sine_data(&user_cnt, data, len / 2 / 2, 2);

    //dual to mono
    for (int i = 0; i < len / 2 / 2; i++) {
        /* data[i] = ((s32)(data[i*2]) + (s32)(data[i*2-1])) / 2; */
        data[i] = data[i * 2];
    }
    len = len / 2;

    if (G_stream != NULL && (G_stream->release == 0)) {
        cbuf_write(&iis_in_raw_cbuf, data, len);
        os_sem_set(&G_stream->sem, 0);
        os_sem_post(&G_stream->sem);
    }
}

#endif // TCFG_AUDIO_INPUT_IIS


/*----------------------------------------------------------------------------*/
/**@brief    打开mic
   @param
   @return
   @note
*/
/*----------------------------------------------------------------------------*/
bool mic_stream_start(struct __mic_stream  *stream)
{
    /* sys_hi_timer_add(NULL, user_cal_total_recv_sample_1s, 1000); *//* 调试用1s计数打印, 阻塞音频路径, 测试时关闭 */
    if (stream) {
        G_stream = stream;
#if ((TCFG_IIS_INPUT_EN == 1))
        // ALINK_EN(0);
        audio_iis_input_start(TCFG_IIS_INPUT_PORT, TCFG_IIS_INPUT_DATAPORT_SEL, iis_output_to_buf); //IIS输入使用通道1
        // ALINK_EN(1);
        return true;
#else // TCFG_AUDIO_INPUT_IIS
        if (audio_mic_open(&stream->mic_ch, stream->parm->sample_rate, stream->parm->mic_gain) == 0) {
            stream->adc_output.handler = adc_output_to_buf;
            stream->adc_output.priv = stream;
            audio_mic_add_output(&stream->adc_output);
            audio_mic_start(&stream->mic_ch);
            audio_mic_0dB_en(1);//关闭mic前置6dB增益，默认打开
            log_i("mic_stream_start ok 11\n");
            return true;
        }
#endif
    }
    return false;
}
/*----------------------------------------------------------------------------*/
/**@brief    关闭mic数据流
   @param
   @return
   @note
*/
/*----------------------------------------------------------------------------*/
void mic_stream_destroy(struct __mic_stream **hdl)
{
    int err = 0;
    if ((hdl == NULL) || (*hdl == NULL)) {
        return ;
    }

    struct __mic_stream *stream = *hdl;
    stream->release = 1;

    os_sem_set(&stream->sem, 0);
    os_sem_post(&stream->sem);

    while (stream->busy) {
        os_time_dly(5);
    }
#if TCFG_IIS_INPUT_EN
#if TCFG_IIS_OUTPUT_EN
        alink_channel_close(TCFG_IIS_INPUT_PORT,TCFG_IIS_INPUT_DATAPORT_SEL);
#endif // TCFG_AUDIO_OUTPUT_IIS
#else // TCFG_AUDIO_INPUT_IIS
    audio_mic_close(&stream->mic_ch, &stream->adc_output);
#endif

    err = task_kill(MIC_STREAM_TASK_NAME);
    os_sem_del(&stream->sem, 0);

    local_irq_disable();
    free(*hdl);
    *hdl = NULL;
    __this = NULL;
    G_stream = NULL;
#if TCFG_IIS_INPUT_EN
    iis_in_src_cbuf_exit();
#endif
    local_irq_enable();
}

#endif//TCFG_MIC_EFFECT_ENABLE
