#include "asm/includes.h"
#include "media/includes.h"
#include "system/includes.h"
#include "audio_tomcat.h"


struct sys_tomcat_pram tomcat_pram =
{
    .voice_energy = 0,
    .workmode = TOMCAT_LISTENING,
};

//目前只实现计算单通道
/**
 * @description:
 * @param {s16} *data
 * @param {u16} len
 * @param {u8} channels
 * @return {*}
 */
int audio_data_automute(s16 *data, u16 len, u8 channels)
{
    //参数定义
    #define CALC_DATA_SUM 16000   //多长时间更新一次数据

    u16 points = len / 2;
    u16 index;
    static s32 min = 0xfffff;
    static s32 max = -100000;
    static s32 cnt_sum = 0;
    s32 db = 0;

    for (index = 0; index < points; index += channels) {
        db = data[index];
        cnt_sum++;
        if (cnt_sum > CALC_DATA_SUM) {
            printf("update : %d ———— %d\t%d\n",max-min,max,min);
            cnt_sum = 0;
            min = 0xfffff;
            max = -100000;
        }
        if (min > db)
            min = db;
        if (max < db)
            max = db;
    }
    return max - min;
}


/**
 * @description:
 * @param {s16} *data
 * @param {u16} len
 * @param {u8} channels
 * @return {*}
 */
int tomcat_rec_deal(s16 *data, u16 len, u8 channels)
{
    #define CALC_DATA_SUM 160   //多长时间更新一次数据
    #define FILTER_DATA_SUM 20   //

    u16 points = len / 2;
    u16 index;
    static s32 min = 0xfffff;
    static s32 max = -100000;
    static s32 cnt_sum = 0;
    s32 db = 0;

    static u8 no_speaking_delay = 0;
    static u8 speaking_delay = 0;
    u8 calc_end_flag = 0;
    u8 ret = 0;


    for (index = 0; index < points; index += channels) {
        db = data[index];
        cnt_sum++;
        if (cnt_sum > CALC_DATA_SUM) {
            //printf("update : %d ———— %d\t%d\n",max-min,max,min);
            cnt_sum = 0;
            calc_end_flag = 1;
            min = 0xfffff;
            max = -100000;
        }
        if (min > db)
            min = db;
        if (max < db)
            max = db;
    }


    if(calc_end_flag){
        //录音处理
        if(max - min > 3000){
            no_speaking_delay = 0;
            //说话
            if(speaking_delay < 5){
                speaking_delay++;
                if(speaking_delay == 5){
                    tomcat_pram.workmode = TOMCAT_SPEAKING;
                    ret = tomcat_pram.workmode;
                }
            }
        }else{
            //没有说话
            speaking_delay = 0;
            if(tomcat_pram.workmode == TOMCAT_SPEAKING){
                if(no_speaking_delay < FILTER_DATA_SUM){
                    no_speaking_delay++;
                    if(no_speaking_delay == FILTER_DATA_SUM){
                        tomcat_pram.workmode = TOMCAT_PLAYING;
                        ret = tomcat_pram.workmode;
                    }
                }
            }
        }
    }

    return ret;
}

