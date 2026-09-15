#include "asm/includes.h"
#include "media/includes.h"
#include "system/includes.h"
#include "app_config.h"
#include "circular_buf.h"
#include "audio_iis.h"
#include "audio_link.h"
#include "common/Resample_api.h"


#define IIS_DEBUG_ENABLE  	1
#if IIS_DEBUG_ENABLE
#define iis_debug       printf
#else
#define iis_debug(...)
#endif

#if (TCFG_IIS_ENABLE && TCFG_IIS_OUTPUT_EN)

#define IIS_RESAMPLE_USE_BUF_SIZE		1

#define IIS_TX_BUF_LEN 	(8*1024)
struct _iis_output {
    u32 in_sample_rate;
    u32 out_sample_rate;
    cbuffer_t cbuf;
    u8 buf[IIS_TX_BUF_LEN];
    struct audio_src_handle *hw_src;
    struct audio_stream_entry entry;
#if (IIS_RESAMPLE_USE_BUF_SIZE)
    int resample_dir;
#else
    int sr_cal_timer;
    u32 points_total;
    u16 cnt_total;
#endif
    u8 ch : 4;
    u8 flag : 1;
    u8 need_resume : 1;
} *iis_output_hdl = NULL;

static u32 iis_srI_last = 0;

struct audio_sample_sync *iis_samp_sync = NULL;
int iis_samp_sync_step = 0;

static void audio_stream_iis_src_open(void);
static void audio_stream_iis_src_close(void);

static int audio_stream_iis_data_handler(struct audio_stream_entry *entry,  struct audio_data_frame *in, struct audio_data_frame *out)

{
    u32 len = 0;
    if (iis_srI_last  != in->sample_rate) {
        iis_debug("in:%d ---%d\n", iis_srI_last, in->sample_rate);
        audio_iis_output_set_srI(in->sample_rate);
    }

#if (IIS_RESAMPLE_USE_BUF_SIZE)
    if (iis_output_hdl->hw_src) {
        u32 sample_rate = TCFG_IIS_OUTPUT_SR;
        u32 buf_size = cbuf_get_data_len(&(iis_output_hdl->cbuf));
        if (buf_size >= (IIS_TX_BUF_LEN * 3 / 4)) {
            /* putchar('-'); */
            sample_rate = TCFG_IIS_OUTPUT_SR - (TCFG_IIS_OUTPUT_SR * 5 / 10000);
            if (iis_output_hdl->resample_dir >= 0) {
                iis_output_hdl->resample_dir = -1;
            } else {
                iis_output_hdl->resample_dir --;
                int resr = (iis_output_hdl->resample_dir >> 3);
                if (resr < -10) {
                    resr = -10;
                }
                sample_rate += (resr * (TCFG_IIS_OUTPUT_SR * 5 / 10000));
                /* put_u16hex(sample_rate); */
            }
        } else if (buf_size <= (IIS_TX_BUF_LEN / 4)) {
            /* putchar('+'); */
            sample_rate = TCFG_IIS_OUTPUT_SR + (TCFG_IIS_OUTPUT_SR * 5 / 10000);
            if (iis_output_hdl->resample_dir <= 0) {
                iis_output_hdl->resample_dir = 1;
            } else {
                iis_output_hdl->resample_dir ++;
                int resr = (iis_output_hdl->resample_dir >> 3);
                if (resr > 10) {
                    resr = 10;
                }
                sample_rate += (resr * (TCFG_IIS_OUTPUT_SR * 5 / 10000));
                /* put_u16hex(sample_rate); */
            }
        } else {
            iis_output_hdl->resample_dir = 0;
            /* putchar('='); */
        }
        if (sample_rate != TCFG_IIS_OUTPUT_SR) {
            iis_output_hdl->out_sample_rate = sample_rate;
            audio_hw_src_set_rate(iis_output_hdl->hw_src, \
                                  iis_output_hdl->in_sample_rate, \
                                  iis_output_hdl->out_sample_rate);
        }
    }
#endif

    if (in->data_len) {
        len = audio_iis_output_sync_write(in->data, in->data_len, in->data_sync);
        if (len != in->data_len) {
            local_irq_disable();
            iis_output_hdl->need_resume = 1;
            local_irq_enable();
            printf("%s %d in->data_len:%d, len:%d, ERROR!!!!\n", __func__, __LINE__, in->data_len, len);
        }
    }
    return len;
}

static void audio_stream_iis_data_clear(struct audio_stream_entry *entry)
{
#if (IIS_RESAMPLE_USE_BUF_SIZE)
    if (iis_output_hdl->hw_src) {
        // 开关一次src，避免src中残留数据
        audio_stream_iis_src_close();
        iis_output_hdl->out_sample_rate = TCFG_IIS_OUTPUT_SR;
        iis_output_hdl->resample_dir = 0;
        audio_stream_iis_src_open();
    }
#endif
    if (iis_samp_sync && iis_samp_sync_step == 2) {
        iis_samp_sync_step = 1;
    }

    cbuf_clear(&(iis_output_hdl->cbuf));
    iis_debug("iis clear\n");
}

static void audio_iis_src_irq_cb(void *hdl)
{
    if (iis_output_hdl) {
        audio_stream_resume(&(iis_output_hdl->entry));
    }
}

int audio_iis_src_output_handler(void *parm, s16 *data, int len)
{
    int wlen = iis_output_hdl->cbuf.total_len - iis_output_hdl->cbuf.data_len;
    if (wlen > len) {
        wlen = len;
    }
    wlen = cbuf_write(&(iis_output_hdl->cbuf), data, wlen);
    if (wlen != len) {
        local_irq_disable();
        iis_output_hdl->need_resume = 1;
        local_irq_enable();
    }
    return wlen;
}

int audio_iis_output_sync_write(s16 *data, u32 len, u8 data_sync)
{
    u32 wlen = 0;

    if (data_sync) {
        if (len && iis_samp_sync && iis_samp_sync_step == 1 && iis_output_hdl) {
            iis_samp_sync_step = 2;
            audio_sample_sync_output_begin(iis_samp_sync, 0, iis_output_hdl->in_sample_rate);
        }
    } else {
        if (iis_samp_sync_step == 2) {
            iis_samp_sync_step = 1;
            if (iis_samp_sync) {
                audio_sample_sync_stop(iis_samp_sync);
            } else {
                iis_samp_sync_step = 0;
            }
        }
    }

    if (len) {
        wlen = audio_iis_output_write(data, len);
    }

    return wlen;
}


/*
 * DAC -> IIS 软件变采样
 * IIS做从机时，SCLK/LRCK由下级设备提供，其实际采样率与标称值有偏差，且与DAC时钟
 * 不同源。两者频差会让cbuf被逐渐抽干或撑满，长时间播放必现杂音。
 * 这里在写cbuf之前做一次变采样，并按cbuf水位微调输入采样率，让生产速率跟随IIS的
 * 读取速率。数据量本身不变，变的只是点数。
 * 参考 duplex_earphone.c 的 dac_to_iis_data_pro_handler_data / wireless_mic_handle_tx。
 */
#define IIS_SW_SRC_ENABLE           (TCFG_IIS_MODE)             //IIS做从机才需要做漂移校正
#define IIS_SW_SRC_DIFF_MAX         200                         //输入采样率上下浮动范围(Hz)
                                                                //参考文件是20Hz(±417ppm)，但本板实测iis从机时钟偏差
                                                                //在1600ppm以上(见 in_sr 卡在钳位值、cbuf 单向漂移的日志)，
                                                                //20Hz根本拉不回来，这里放宽到±200Hz(±4167ppm)
#define IIS_SW_SRC_BUF_TOP          (IIS_TX_BUF_LEN * 5 / 8)    //水位上限
#define IIS_SW_SRC_BUF_BOTTOM       (IIS_TX_BUF_LEN * 3 / 8)    //水位下限
                                                                //参考文件用的是 5/6 和 1/6，但那是6K缓存、且它的写入包更小。
                                                                //门限必须给"至少一包"留出余量：水位涨到门限后这一包还是要写
                                                                //进去的，写不进去cbuf_write就返回0、数据被丢，就是听到的杂音。
                                                                //本板一包约1K，取 5/8 时 8K*5/8=5120，写满一包才6144，余量充足
#define IIS_SW_SRC_TEMP_POINTS      2048                        //变采样输出缓存(点)
#define IIS_SW_SRC_DEBUG_ENABLE     1
#define IIS_SW_SRC_DEBUG_INTERVAL   200                         //约1秒打印一次

static RS_STUCT_API *iis_sw_src_api = NULL;
static u8 *iis_sw_src_buf = NULL;
static u32 iis_sw_src_base_sr = 0;
static u32 iis_sw_src_in_sr = 0;
static u32 iis_sw_src_in_sr_top = 0;
static u32 iis_sw_src_in_sr_botton = 0;
static s16 iis_sw_src_temp[IIS_SW_SRC_TEMP_POINTS];
#if IIS_SW_SRC_DEBUG_ENABLE
static u32 iis_sw_src_dbg_cnt = 0;
#endif

static void audio_iis_sw_src_set_base_sr(u32 sample_rate)
{
#if IIS_SW_SRC_ENABLE
    if (iis_sw_src_api == NULL || iis_sw_src_base_sr == sample_rate) {
        return;
    }
    iis_sw_src_base_sr = sample_rate;
    iis_sw_src_in_sr = sample_rate;
    iis_sw_src_in_sr_top = sample_rate + IIS_SW_SRC_DIFF_MAX;
    iis_sw_src_in_sr_botton = sample_rate - IIS_SW_SRC_DIFF_MAX;
#endif
}

static void audio_iis_sw_src_open(u32 sample_rate)
{
#if IIS_SW_SRC_ENABLE
    RS_PARA_STRUCT rs_para_obj;

    if (iis_sw_src_api) {
        return;
    }

    iis_sw_src_api = get_rs16_context();
    ASSERT(iis_sw_src_api, "iis sw src get_rs16_context err!\n");
    iis_debug("iis sw src need_buf = %d\n", iis_sw_src_api->need_buf());

    iis_sw_src_buf = zalloc(iis_sw_src_api->need_buf());
    ASSERT(iis_sw_src_buf, "iis sw src malloc err!\n");

    rs_para_obj.nch = 2;//IIS输出固定为立体声
    rs_para_obj.new_insample = sample_rate;
    rs_para_obj.new_outsample = TCFG_IIS_OUTPUT_SR;
    iis_sw_src_api->open(iis_sw_src_buf, &rs_para_obj);

    audio_iis_sw_src_set_base_sr(sample_rate);
#endif
}

static void audio_iis_sw_src_close(void)
{
    if (iis_sw_src_buf) {
        free(iis_sw_src_buf);
        iis_sw_src_buf = NULL;
    }
    iis_sw_src_api = NULL;
    iis_sw_src_base_sr = 0;
    iis_sw_src_in_sr = 0;
}

/*
 * 按cbuf水位微调输入采样率，再做一次变采样写进cbuf。
 * 水位越上限 -> 输入采样率 +2Hz，同样的输入产出更少的点，水位回落；
 * 水位越下限 -2Hz。和参考文件 duplex_earphone.c 的 dac_to_iis_data_pro_handler_data 一致。
 */
static u32 audio_iis_sw_src_write(s16 *data, u32 len)
{
    u32 cbuf_len = cbuf_get_data_len(&(iis_output_hdl->cbuf));

    if (cbuf_len > IIS_SW_SRC_BUF_TOP) {
        iis_sw_src_in_sr += 2;
        if (iis_sw_src_in_sr > iis_sw_src_in_sr_top) {
            iis_sw_src_in_sr = iis_sw_src_in_sr_top;
        }
    } else if (cbuf_len < IIS_SW_SRC_BUF_BOTTOM) {
        iis_sw_src_in_sr -= 2;
        if (iis_sw_src_in_sr < iis_sw_src_in_sr_botton) {
            iis_sw_src_in_sr = iis_sw_src_in_sr_botton;
        }
    }

    if (iis_sw_src_api && iis_sw_src_buf) {
        iis_sw_src_api->set_sr(iis_sw_src_buf, iis_sw_src_in_sr);

        //run()的len和返回值都是点数(nch=2时同样按short计数)
        len = iis_sw_src_api->run(iis_sw_src_buf, data, len >> 1, iis_sw_src_temp);
        len <<= 1;
    }

    u32 wlen = cbuf_write(&(iis_output_hdl->cbuf), iis_sw_src_temp, len);
    if (wlen != len) {
        printf("cbuf write err, wlen %d/%d\n", wlen, len);
    }

#if IIS_SW_SRC_DEBUG_ENABLE
    if (++iis_sw_src_dbg_cnt >= IIS_SW_SRC_DEBUG_INTERVAL) {
        iis_sw_src_dbg_cnt = 0;
        printf("[iis src] cbuf %d, in_sr %d, out %d\n", cbuf_len, iis_sw_src_in_sr, len);
    }
#endif

    return len;
}

int audio_iis_output_write(s16 *data, u32 len)
{
    u32 wlen = 0;

    if (iis_output_hdl) {
        if (iis_output_hdl->hw_src) {
            wlen = audio_src_resample_write(iis_output_hdl->hw_src, data, len);
        } else if (iis_sw_src_api && iis_sw_src_buf && len) {
            //软件变采样后写cbuf，变采样前后长度不再一一对应，对外仍按"输入是否全部收下"返回
            wlen = (audio_iis_sw_src_write(data, len) > 0) ? len : 0;
        } else {
            wlen = cbuf_write(&(iis_output_hdl->cbuf), data, len);
        }
        if (wlen != len) {
            local_irq_disable();
            iis_output_hdl->need_resume = 1;
            local_irq_enable();
        }
    }
    return wlen;
}

void audio_iis_tx_isr(u8 idx, s16 *data, u32 len)
{
    u32 wlen = 0;
    u32 rlen = 0;
    if (iis_output_hdl) {
        local_irq_disable();
        if (iis_output_hdl->need_resume) {
            iis_output_hdl->need_resume = 0;
            local_irq_enable();
            audio_stream_resume(&(iis_output_hdl->entry));
        } else {
            local_irq_enable();
        }


#if (!IIS_RESAMPLE_USE_BUF_SIZE)
        iis_output_hdl->points_total += len >> 2;
#endif

        rlen = cbuf_get_data_len(&(iis_output_hdl->cbuf));

#if IIS_SW_SRC_ENABLE
        /*
         * 参考 duplex_earphone.c 的 wireless_mic_handle_tx：
         * 水位过半就认为数据已备好，之后即使偶发不够也不再退出，只补静音。
         * 数据继续留在cbuf里，等下面的数据补上来接着读 —— 这样不会因为一次瞬间
         * 欠载就把flag清掉、再等水位重新爬上来，造成周期性断音。
         */
        if (rlen > (IIS_SW_SRC_BUF_TOP + IIS_SW_SRC_BUF_BOTTOM) / 2) {
            iis_output_hdl->flag = 1;
        }
        if (iis_output_hdl->flag && (rlen >= len)) {
            wlen = cbuf_read(&(iis_output_hdl->cbuf), data, len);
        } else {
            memset(data, 0x00, len);
        }
#else
        if ((iis_output_hdl->flag == 0) && (rlen < (IIS_TX_BUF_LEN / 2))) {
            memset(data, 0x00, len);
            return;
        }
        iis_output_hdl->flag = 1;

        if (rlen >= len) {
            wlen = cbuf_read(&(iis_output_hdl->cbuf), data, len);
        } else {
            iis_debug("iis end, rlen %d/%d\n", rlen, len);
            wlen = cbuf_read(&(iis_output_hdl->cbuf), data, rlen);
            memset((u8 *)data + rlen, 0x00, len - rlen);
            iis_output_hdl->flag = 0;
        }
#endif
        if (iis_samp_sync && iis_samp_sync_step == 2) {
            audio_irq_update_sample_sync_position(iis_samp_sync, (wlen >> 1) / 2);
        }
    }
}

#if (!IIS_RESAMPLE_USE_BUF_SIZE)
void audio_iis_sr_cal_timer(void *param)
{
    if (iis_output_hdl) {
        if (iis_output_hdl->cnt_total == 0) {
            iis_output_hdl->points_total = iis_output_hdl->out_sample_rate;
        }
        iis_output_hdl->cnt_total++;
        if (iis_output_hdl->cnt_total == 0) {
            iis_output_hdl->cnt_total++;
        }
        iis_output_hdl->out_sample_rate = iis_output_hdl->points_total / iis_output_hdl->cnt_total;

        if ((iis_output_hdl->points_total > 0xFFF00000) \
            && ((iis_output_hdl->cnt_total % 2) == 0)) {
            iis_output_hdl->points_total >>= 1;
            iis_output_hdl->cnt_total >>= 1;
        }


        if (iis_output_hdl->hw_src && iis_output_hdl->out_sample_rate) {
            /* iis_debug("iis cal:%d > %d\n", \ */
            /* iis_output_hdl->in_sample_rate, \ */
            /* iis_output_hdl->out_sample_rate); */
            audio_hw_src_set_rate(iis_output_hdl->hw_src, \
                                  iis_output_hdl->in_sample_rate, \
                                  iis_output_hdl->out_sample_rate);
        }
    }
}
#endif /* (!IIS_RESAMPLE_USE_BUF_SIZE) */

void audio_iis_output_set_srI(u32 sample_rate)
{
    iis_debug("audio_iis_output_set_srI %d\n", sample_rate);
    iis_srI_last = sample_rate;
    if (iis_output_hdl) {
        /* iis_output_hdl->points_total = 0; */
        /* iis_output_hdl->cnt_total = 0; */
        iis_output_hdl->in_sample_rate = sample_rate;
        audio_iis_sw_src_set_base_sr(sample_rate);
        if (iis_output_hdl->hw_src) {
            iis_debug("iis set:%d > %d\n", \
                      iis_output_hdl->in_sample_rate, \
                      iis_output_hdl->out_sample_rate);
            audio_hw_src_set_rate(iis_output_hdl->hw_src, \
                                  iis_output_hdl->in_sample_rate, \
                                  iis_output_hdl->out_sample_rate);
        }
    }
}

static void audio_stream_iis_src_open(void)
{
    if (iis_output_hdl->hw_src) {
        return ;
    }
    iis_output_hdl->hw_src = zalloc(sizeof(struct audio_src_handle));
    if (iis_output_hdl->hw_src) {
        audio_hw_src_open(iis_output_hdl->hw_src, 2, SRC_TYPE_RESAMPLE);
        audio_hw_src_set_rate(iis_output_hdl->hw_src, \
                              iis_output_hdl->in_sample_rate, \
                              iis_output_hdl->out_sample_rate);
        iis_debug("audio iis rate:%d -> %d\n", \
                  iis_output_hdl->in_sample_rate, \
                  iis_output_hdl->out_sample_rate);
        audio_src_set_output_handler(iis_output_hdl->hw_src, NULL, audio_iis_src_output_handler);
        audio_src_set_rise_irq_handler(iis_output_hdl->hw_src, NULL, audio_iis_src_irq_cb);
    } else {
        iis_debug("hw_src malloc err ==============\n");
    }
}

static void audio_stream_iis_src_close(void)
{
    printf(">>>>>>>>> %s %d\n", __func__, __LINE__);
    if (iis_output_hdl->hw_src) {
        audio_hw_src_stop(iis_output_hdl->hw_src);
        audio_hw_src_close(iis_output_hdl->hw_src);
        free(iis_output_hdl->hw_src);
        iis_output_hdl->hw_src = NULL;
    }
}

void *audio_iis_output_start(ALINK_PORT port, u8 ch)
{
    if (iis_output_hdl == NULL) {
        iis_debug("audio_iis_output_start\n");
        mem_stats();
        iis_output_hdl = zalloc(sizeof(struct _iis_output));
        if (iis_output_hdl == NULL) {
            iis_debug("audio_iis_output_start malloc err !\n");
            return NULL;
        }
        /* clk_set("sys", 96 * 1000000L); */
        /* clk_set_en(0); */
        cbuf_init(&(iis_output_hdl->cbuf), iis_output_hdl->buf, IIS_TX_BUF_LEN);
        iis_output_hdl->in_sample_rate = iis_srI_last;
        iis_output_hdl->out_sample_rate = TCFG_IIS_OUTPUT_SR;
        iis_output_hdl->ch = ch;

        //IIS做从机时，用软件变采样吸收DAC与IIS输出时钟之间的漂移
        audio_iis_sw_src_open(iis_srI_last ? iis_srI_last : TCFG_IIS_OUTPUT_SR);

#if (!IIS_RESAMPLE_USE_BUF_SIZE)
        iis_output_hdl->sr_cal_timer = sys_hi_timer_add(NULL, audio_iis_sr_cal_timer, 1000);
#endif

        // audio_stream_iis_src_open();

        audio_link_init(port);
        alink_channel_init(port, ch, ALINK_DIR_TX, audio_iis_tx_isr);

        iis_output_hdl->entry.data_handler = audio_stream_iis_data_handler;
        iis_output_hdl->entry.data_clear = audio_stream_iis_data_clear;
        /* mem_stats(); */
        return (&(iis_output_hdl->entry));
    }
    return NULL;
}

void audio_iis_output_stop(ALINK_PORT port)
{
    iis_debug("audio_iis_output_stop\n");
    if (iis_output_hdl) {
        alink_channel_close(port, iis_output_hdl->ch);
        audio_link_uninit(port);

#if (!IIS_RESAMPLE_USE_BUF_SIZE)
        if (iis_output_hdl->sr_cal_timer) {
            sys_hi_timer_del(iis_output_hdl->sr_cal_timer);
        }
#endif

        audio_stream_iis_src_close();
        audio_iis_sw_src_close();

        free(iis_output_hdl);
        iis_output_hdl = NULL;
        /* clk_set_en(1); */
    }
}

static int audio_iis_channel_sync_state_query(void *priv)
{
    int state = SAMPLE_SYNC_DEVICE_IDLE;

    if (iis_output_hdl) {
        state = SAMPLE_SYNC_DEVICE_START;
    }

    return state;
}

static int audio_iis_channel_buf_samples(void *_ch)
{
    if (!iis_output_hdl) {
        return 0;
    }

    /* int timeout = (1000000 / iis_output_hdl->in_sample_rate + 1) * (clk_get("sys") / 1000000); */
    int pcm_num = iis_output_hdl->cbuf.data_len / 2 / 2;

    return pcm_num << PCM_PHASE_BIT;
}


int audio_iis_channel_sync_enable(struct audio_sample_sync *samp_sync)
{
    if (!samp_sync) {
        return -EINVAL;
    }

    iis_samp_sync = samp_sync;
    iis_samp_sync_step = 1;

    struct sample_sync_device_ops device;
    device.data_len = audio_iis_channel_buf_samples;
    device.state_query = audio_iis_channel_sync_state_query;

    audio_sample_sync_set_device(iis_samp_sync, NULL, &device);

    return 0;
}

int audio_iis_channel_sync_disable(struct audio_sample_sync *samp_sync)
{
    if (samp_sync == iis_samp_sync) {
        iis_samp_sync = NULL;
    }
    return 0;
}
#endif // (TCFG_IIS_ENABLE && TCFG_IIS_OUTPUT_EN)





#if (TCFG_IIS_ENABLE && TCFG_IIS_INPUT_EN)

u8 iis_input_state = 0;

void audio_iis_input_start(ALINK_PORT port, u8 ch, void (*handle)(u8 ch, s16 *buf, u32 len))
{
    if (iis_input_state == 0) {
        audio_link_init(port);
        alink_channel_init(port, ch, ALINK_DIR_RX, handle);
        iis_input_state = 1;
    }
}


void audio_iis_input_stop(ALINK_PORT port, u8 ch)
{
    if (iis_input_state) {
        alink_channel_close(port, ch);
        audio_link_uninit(port);
        iis_input_state = 0;
    }
}



#endif //(TCFG_IIS_ENABLE && TCFG_IIS_INPUT_EN)




