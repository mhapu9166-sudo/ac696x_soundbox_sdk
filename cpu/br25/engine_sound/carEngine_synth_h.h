#ifndef  _CARENGGINE_SYNTH_H_
#define  _CARENGGINE_SYNTH_H_

#include "generic/typedef.h"

//该结构由if_decoder_ctrl.h定义，但if_decoder_ctrl.h在lib/media内部定义，无法引用，此处直接定义使用
struct if_decoder_io {
    void *priv ;
    int (*input)(void *priv, u32 addr, void *buf, int len, u8 type);
    /*
    priv -- 私有结构体，由初始化函数提供。
    addr -- 文件位置
    buf  -- 读入地址
    len  -- 读入长度 512 的整数倍
    type -- 0 --同步读（等到数据读回来，函数才返回） ，1 -- 异步读（不等数据读回来，函数就放回）

    */
    int (*check_buf)(void *priv, u32 addr, void *buf);
    int (*output)(void *priv, void *data, int len);
    u32(*get_lslen)(void *priv);
    u32(*store_rev_data)(void *priv, u32 addr, int len);
};


typedef struct _carEngine_synframe_context {
    u32(*needbuf)();
    u32(*open)(void *work_buf, const struct if_decoder_io *decoder_io);
    u32(*run)(void *work_buf);
    u32(*get_sr)(void *work_buf);
    u32(*setLevel)(void *work_buf, int level);
    u32(*FireON)(void *work_buf);
    u32 (*set_maxlevel)(void* work_buf, int maxlevel);
	void (*set_level_speedup)(void* work_buf, int levelspeedup);
	u32(*FireOff)(void* work_buf);
}carEngine_synframe_context;


extern carEngine_synframe_context *get_carE_obj();

#endif