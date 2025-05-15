#include "rcsp_cmd_user.h"
#include "ble_rcsp_server.h"
#include "app_config.h"
#include "app_task.h"

///zyc 2024-10-18
#include "u_head.h"
effect_data_t effect_data;

// CRC16_CCITT 计算方法一
unsigned short CRC16_CCITT (unsigned char *pdata, int len)
{
	//初始值 
	unsigned short crc = 0x0000;
	int i, j;
	for(j = 0; j < len; j++)
	{
		crc ^= pdata[j];

		for (i = 0; i < 8; i++)
		{
			if( (crc & 0x0001) > 0)
			{
				//0x1021 翻转  0x8408
				crc = (crc >> 1) ^ 0x8408;
			}
			else
				crc >>= 1;		
		}
	}
	return crc;
}

//计算方法二（查表法）
unsigned short CRC16_CCITT_T(unsigned char *pdata, unsigned int len)
{
	//CCIT-16,生成式1021反转成8408后的查询表格
    const static unsigned short CRC16_CCIT_Tab[256] =
    {
        0x0000, 0x1189, 0x2312, 0x329b, 0x4624, 0x57ad, 0x6536, 0x74bf,
        0x8c48, 0x9dc1, 0xaf5a, 0xbed3, 0xca6c, 0xdbe5, 0xe97e, 0xf8f7,
        0x1081, 0x0108, 0x3393, 0x221a, 0x56a5, 0x472c, 0x75b7, 0x643e,
        0x9cc9, 0x8d40, 0xbfdb, 0xae52, 0xdaed, 0xcb64, 0xf9ff, 0xe876,
        0x2102, 0x308b, 0x0210, 0x1399, 0x6726, 0x76af, 0x4434, 0x55bd,
        0xad4a, 0xbcc3, 0x8e58, 0x9fd1, 0xeb6e, 0xfae7, 0xc87c, 0xd9f5,
        0x3183, 0x200a, 0x1291, 0x0318, 0x77a7, 0x662e, 0x54b5, 0x453c,
        0xbdcb, 0xac42, 0x9ed9, 0x8f50, 0xfbef, 0xea66, 0xd8fd, 0xc974,
        0x4204, 0x538d, 0x6116, 0x709f, 0x0420, 0x15a9, 0x2732, 0x36bb,
        0xce4c, 0xdfc5, 0xed5e, 0xfcd7, 0x8868, 0x99e1, 0xab7a, 0xbaf3,
        0x5285, 0x430c, 0x7197, 0x601e, 0x14a1, 0x0528, 0x37b3, 0x263a,
        0xdecd, 0xcf44, 0xfddf, 0xec56, 0x98e9, 0x8960, 0xbbfb, 0xaa72,
        0x6306, 0x728f, 0x4014, 0x519d, 0x2522, 0x34ab, 0x0630, 0x17b9,
        0xef4e, 0xfec7, 0xcc5c, 0xddd5, 0xa96a, 0xb8e3, 0x8a78, 0x9bf1,
        0x7387, 0x620e, 0x5095, 0x411c, 0x35a3, 0x242a, 0x16b1, 0x0738,
        0xffcf, 0xee46, 0xdcdd, 0xcd54, 0xb9eb, 0xa862, 0x9af9, 0x8b70,
        0x8408, 0x9581, 0xa71a, 0xb693, 0xc22c, 0xd3a5, 0xe13e, 0xf0b7,
        0x0840, 0x19c9, 0x2b52, 0x3adb, 0x4e64, 0x5fed, 0x6d76, 0x7cff,
        0x9489, 0x8500, 0xb79b, 0xa612, 0xd2ad, 0xc324, 0xf1bf, 0xe036,
        0x18c1, 0x0948, 0x3bd3, 0x2a5a, 0x5ee5, 0x4f6c, 0x7df7, 0x6c7e,
        0xa50a, 0xb483, 0x8618, 0x9791, 0xe32e, 0xf2a7, 0xc03c, 0xd1b5,
        0x2942, 0x38cb, 0x0a50, 0x1bd9, 0x6f66, 0x7eef, 0x4c74, 0x5dfd,
        0xb58b, 0xa402, 0x9699, 0x8710, 0xf3af, 0xe226, 0xd0bd, 0xc134,
        0x39c3, 0x284a, 0x1ad1, 0x0b58, 0x7fe7, 0x6e6e, 0x5cf5, 0x4d7c,
        0xc60c, 0xd785, 0xe51e, 0xf497, 0x8028, 0x91a1, 0xa33a, 0xb2b3,
        0x4a44, 0x5bcd, 0x6956, 0x78df, 0x0c60, 0x1de9, 0x2f72, 0x3efb,
        0xd68d, 0xc704, 0xf59f, 0xe416, 0x90a9, 0x8120, 0xb3bb, 0xa232,
        0x5ac5, 0x4b4c, 0x79d7, 0x685e, 0x1ce1, 0x0d68, 0x3ff3, 0x2e7a,
        0xe70e, 0xf687, 0xc41c, 0xd595, 0xa12a, 0xb0a3, 0x8238, 0x93b1,
        0x6b46, 0x7acf, 0x4854, 0x59dd, 0x2d62, 0x3ceb, 0x0e70, 0x1ff9,
        0xf78f, 0xe606, 0xd49d, 0xc514, 0xb1ab, 0xa022, 0x92b9, 0x8330,
        0x7bc7, 0x6a4e, 0x58d5, 0x495c, 0x3de3, 0x2c6a, 0x1ef1, 0x0f78
    };
    
    //初始值 
    unsigned short crc = 0x0000;
    while (len--)
        crc = (crc >> 8) ^ CRC16_CCIT_Tab[(crc ^ *pdata++) & 0xff];
    return crc;
}

u8 get_cur_mic_vol(void)
{
    return 5;
}

void set_cur_mic_vol(u8 vol)
{
    
}

u8 get_cur_vocal_switch(void)
{
    return g_tPrj.var.vocal_switch_status;
}

void set_cur_vocal_switch(u8 switch_val)
{
    g_tPrj.var.vocal_switch_status = switch_val;
    vocal_remove_switch(g_tPrj.var.vocal_switch_status);

	///zyc 2024-11-14
    ///提示音要放到下面，否则会被消掉播不出来
    if(g_tPrj.var.vocal_switch_status == OPEN_STATUS){
        tone_play(TONE_VOCAL_ON,1);
    }
    else{
        tone_play(TONE_VOCAL_OFF,1);
    }
	/***/
}

u8 get_cur_mic_switch(void)
{
    return 0;
}

void set_cur_mic_switch(u8 switch_val)
{
    
}

void rcsp_user_cmd_effect_data_deal(void)
{
    ///当前音效模式和发过来的数据模式不一样，则更新
    if(effect_data.effect_mode != u_effect_loop_mode_get()){
        u_effect_mode_set(effect_data.effect_mode);
    }

    // //当前麦音量与发过来的数据不一样，则更新
    // if(effect_data.mic_vol != get_cur_mic_vol()){
    //     set_cur_mic_vol(effect_data.mic_vol);
    // }

    //当前伴奏音量与发过来的数据不一样，则更新
    if(effect_data.accpmpamiment_vol != u_effect_get_accompaniment()){
        u_effect_set_accompaniment(effect_data.accpmpamiment_vol);
    }

    //当前消原音开关与发过来的数据不一样，则更新
    if(effect_data.vocal_switch != get_cur_vocal_switch()){
        set_cur_vocal_switch(effect_data.vocal_switch);
    }

    // //当前话筒开关与发过来的数据不一样，则更新
    // if(effect_data.mic_switch != get_cur_mic_switch()){
    //     set_cur_mic_switch(effect_data.mic_switch);
    // }
}
/***/

///zyc 2024-12-03
app_rgb_data_t app_rgb_data;
/***/


#if RCSP_MODE
u8 tmp_send_buf[6];
u8 pic_send_buf[8];
u8 pic_temp_data[300];

u16 pic_rsp_timeout_id = 0;
void pic_data_rsp_timeout_cb(void *priv)
{
    printf("超时watch 端没有响应");
    pic_send_buf[2] = 0x00;
    #if 1
    rcsp_user_cmd_send(pic_send_buf,sizeof(pic_send_buf)-2);
    #endif
    JL_CMD_response_send(pic_send_buf[6], JL_PRO_STATUS_SUCCESS, pic_send_buf[7], pic_send_buf, sizeof(tmp_send_buf)-2);
    pic_rsp_timeout_id = 0;
}

void pic_data_rsp_timeout_del(void)
{
    if(pic_rsp_timeout_id) {
        sys_timeout_del(pic_rsp_timeout_id);
        pic_rsp_timeout_id = 0;
    }
}

void pic_data_recv_ack_deal(void)
{
    printf("watch ack响应");
    #if 1
    rcsp_user_cmd_send(pic_send_buf,sizeof(pic_send_buf)-2);
    #endif
    JL_CMD_response_send(pic_send_buf[6], JL_PRO_STATUS_SUCCESS, pic_send_buf[7], pic_send_buf, sizeof(tmp_send_buf)-2);

}

void pic_data_recv_nack_deal(void)
{
    printf("watch nack响应");
    pic_send_buf[2] = 0x00;
    #if 1
    rcsp_user_cmd_send(pic_send_buf,sizeof(pic_send_buf)-2);
    #endif
    JL_CMD_response_send(pic_send_buf[6], JL_PRO_STATUS_SUCCESS, pic_send_buf[7], pic_send_buf, sizeof(tmp_send_buf)-2);
}

//*----------------------------------------------------------------------------*/
/**@brief    rcsp自定义命令数据接收处理
   @param    priv:全局rcsp结构体， OpCode:当前命令， OpCode_SN:当前的SN值， data:数据， len:数据长度
   @return
   @note	 二次开发需要增加自定义命令，通过JL_OPCODE_CUSTOMER_USER进行扩展，
  			 不要定义这个命令以外的命令，避免后续SDK更新导致命令冲突
*/
/*----------------------------------------------------------------------------*/

void rcsp_user_cmd_recieve(void *priv, u8 OpCode, u8 OpCode_SN, u8 *data, u16 len)
{
    //自定义数据接收
    printf("%s:", __FUNCTION__);
    printf("OpCode %d OpCode_SN %d",OpCode,OpCode_SN);
    put_buf(data, len);
    if(len) {
        int cmd = data[0];
        switch (cmd)
        {
        case USER_CMD_MIC_CONNECTION:
            r_printf("USER_CMD_MIC_CONNECTION\n");
            //1、App查询麦克风状态（01FF）；//设备收到该指令主动进行上报
            // 2、BT回复或上报设备模式。（如上报当前为插入状态：0101）
            if(data[1] == 0xFF) {//收到01FF，主动上报
                int cur_mic1_status = 0;
                int cur_mic2_status = 0;
                if(g_tPrj.var.mic_connect_num){///只要有连上，第一个就显示
                    cur_mic1_status = 1;
                }
                if(g_tPrj.var.mic_connect_num == 2){///连上两个，第二个才显示
                    cur_mic2_status = 1;
                }
                //u8 tmp_send_buf[] = {USER_CMD_MIC_CONNECTION, cur_mic1_status, cur_mic2_status};
                tmp_send_buf[0] = USER_CMD_MIC_CONNECTION;
                tmp_send_buf[1] = cur_mic1_status;
                tmp_send_buf[2] = cur_mic2_status;
                // rcsp_user_cmd_send(tmp_send_buf, sizeof(tmp_send_buf));
                #if 1 // SK68PRO_APP_ENABLE
                //需要用 rcsp_user_cmd_send 回复，APP端才能收到
                rcsp_user_cmd_send(tmp_send_buf, 3/*sizeof(tmp_send_buf)*/);
                #endif
                JL_CMD_response_send(OpCode, JL_PRO_STATUS_SUCCESS, OpCode_SN, tmp_send_buf, 3/*sizeof(tmp_send_buf)*/);
            }
            else {
                
            }
            break;
        // case USER_CMD_DEVICE_MODE_SWITCH:
        //     r_printf("USER_CMD_DEVICE_MODE_SWITCH\n");
        //     extern int app_task_switch_to(u8 app_task);
        //     // 1、App查询设备模式（02FF）；//设备收到该指令主动进行上报
        //     // 2、App设置设备模式（如设置为TF卡模式：0101）；
        //     // 3、BT回复或上报设备模式。（如上报当前为TF卡模式：0101）蓝牙模式：0x00，TF卡模式：0x01，AUX模式：0x02，USB模式：0x03
        //     if(len == 2) {
        //         int cur_mode = data[1];
        //         if(data[1] == 0xFF) {//收到02FF，主动上报当前模式
        //             cur_mode = g_tPrj.var.device_mode;
        //         }
        //         u8 tmp_send_buf[] = {cur_mode};
        //         // rcsp_user_cmd_send(tmp_send_buf, sizeof(tmp_send_buf));
        //         JL_CMD_response_send(OpCode, JL_PRO_STATUS_SUCCESS, OpCode_SN, tmp_send_buf, sizeof(tmp_send_buf));
        //         if(data[1] != 0xFF) {
        //             app_task_put_key_msg(KEY_APP_SET_MODE,cur_mode);
        //         }
        //     }
        //     else {
        //         printf("USER_CMD_DEVICE_MODE_SWITCH数据长度应该是2个");
        //     }
        //     break;
        case USER_CMD_SCREEN_BRIGHTNESS_ADJUST:
            r_printf("USER_CMD_SCREEN_BRIGHTNESS_ADJUST = %d",data[1]);
            // 1、App查询当前屏幕亮度：
            // 示例：
            //     发送：03FF //设备收到该指令主动进行上报
            //     回复：0308（亮度从0-10）
            // 2、App调节亮度：
            // 示例：
            //     发送：0305（传5的亮度）
            //     回复：0305
            // 3、BT上报亮度变化:
            // 示例：
            //     上报：030A（10的亮度）
            
            if(len == 2) {
                int cur_brightness = data[1];
                if(data[1] == 0xFF) {//收到03FF，主动上报
                    cur_brightness = get_device_brightness();
                    //u8 tmp_send_buf[] = {USER_CMD_SCREEN_BRIGHTNESS_ADJUST,cur_brightness};
                    tmp_send_buf[0] = USER_CMD_SCREEN_BRIGHTNESS_ADJUST;
                    tmp_send_buf[1] = cur_brightness;
                }
                // rcsp_user_cmd_send(tmp_send_buf, sizeof(tmp_send_buf));
                #if 1 // SK68PRO_APP_ENABLE
                //需要用 rcsp_user_cmd_send 回复，APP端才能收到
                rcsp_user_cmd_send(tmp_send_buf, 2/*sizeof(tmp_send_buf)*/);
                #endif
                JL_CMD_response_send(OpCode, JL_PRO_STATUS_SUCCESS, OpCode_SN, tmp_send_buf, 2/*sizeof(tmp_send_buf)*/);

                if(data[1] != 0xFF) {
                    ///推送消息串口发送数据到7014去设置对应亮度等级
                    ///zyc 2024-10-25 不确定什么原因，参数为10时，消息推送不出去， 
                    //所以这里做下特殊处理，当参数为10时，发送11，由 KEY_APP_SET_BRIGHTNESS 处理(大于10就默认为10)
                    if(cur_brightness == 10){
                        app_task_put_key_msg(KEY_APP_SET_BRIGHTNESS, 11);
                    }
                    else
                    /***/
                    app_task_put_key_msg(KEY_APP_SET_BRIGHTNESS, cur_brightness);
                }
            }
            else {
                printf("USER_CMD_SCREEN_BRIGHTNESS_ADJUST数据长度应该是2个");
            }
            break;

        case USER_CMD_LANGUAGE_CHANGE:
            r_printf("USER_CMD_LANGUAGE_CHANGE");
            // 1、App查询当前语言（04FF）；//设备收到该指令主动进行上报
            // 2、App设置语言（如设置为英语：0401）；
            // 3、BT回复或上报设备模式。（如上报当前为TF卡模式：0401）		
            if(len == 2){
                int cur_language = data[1];
                if(data[1] == 0xFF) {//收到04FF，主动上报
                    cur_language = get_device_language();
                    //u8 tmp_send_buf[] = {USER_CMD_LANGUAGE_CHANGE,cur_language};
                    tmp_send_buf[0] = USER_CMD_LANGUAGE_CHANGE;
                    tmp_send_buf[1] = cur_language;
                }
                // rcsp_user_cmd_send(tmp_send_buf, sizeof(tmp_send_buf));
                #if 1 // SK68PRO_APP_ENABLE
                //需要用 rcsp_user_cmd_send 回复，APP端才能收到
                rcsp_user_cmd_send(tmp_send_buf, 2/*sizeof(tmp_send_buf)*/);
                #endif
                JL_CMD_response_send(OpCode, JL_PRO_STATUS_SUCCESS, OpCode_SN, tmp_send_buf, 2/*sizeof(tmp_send_buf)*/);

                if(data[1] != 0xFF){
                    ///推送消息串口发送数据到7014去设置对应亮度等级
                    app_task_put_key_msg(KEY_APP_SET_LANGUAGE, cur_language);
                }
            }
            else{
                printf("USER_CMD_LANGUAGE_CHANGE数据长度应该是2个");
            }
            break;

        case USER_CMD_LOCK_SCREEN_WALLPAPER:
            r_printf("USER_CMD_LOCK_SCREEN_WALLPAPER");	
            static u8 pic_type = 0x00;
            static int data_pack_cnt = 0;
            //这边对接收到的数据做以下本地CRC检验
            int local_crc16 = CRC16_CCITT_T(data, len-2);
            int remote_crc16 = (data[len-2]<<8)|data[len-1];
            u8 err_code = 0;
            u8 is_success = 0;

            printf("local_crc16=0x%x,remote_crc16=0x%x",local_crc16,remote_crc16);            
            if(local_crc16 == remote_crc16) {
                is_success = 0x01;
            } else {
                r_printf("USER_CMD_LOCK_SCREEN_WALLPAPER CRC校验失败");
                tmp_send_buf[2] = data[1];
                tmp_send_buf[2] = is_success;
                tmp_send_buf[3] = err_code;
                int crc16_t = CRC16(tmp_send_buf, 4);
                tmp_send_buf[4] = (crc16_t>>8)&0xFF;
                tmp_send_buf[5] = crc16_t&0xFF;
                #if 1
                rcsp_user_cmd_send(tmp_send_buf,sizeof(tmp_send_buf));
                #endif
                JL_CMD_response_send(OpCode, JL_PRO_STATUS_SUCCESS, OpCode_SN, tmp_send_buf, sizeof(tmp_send_buf));
                break;//出现错误直接回复异常并退出
            }

            memset(tmp_send_buf,0x00,sizeof(tmp_send_buf));
            tmp_send_buf[0] = USER_CMD_LOCK_SCREEN_WALLPAPER;
            if((data[1] == 0x00)) {
                //准备发送数据
                // line_inf
                tmp_send_buf[1] = data[1];
                //设定一个标志表示正在进行图片传输，屏蔽掉的其它串口数据发送
                //通知7014准备接收数据
                update_to_app_fun_uninit();
                top_layout_icon_status_sync_uninit();
                send_wakeup_cmd_fun_uninit();
                
                memset(pic_temp_data,0x00,sizeof(pic_temp_data));
                pic_type = data[2];
                data_pack_cnt = 0;
                pic_temp_data[0] = 0x5A;
                pic_temp_data[1] = 0xA5;
                pic_temp_data[2] = pic_type;//00壁纸，01锁屏皮质
                pic_temp_data[3] = data[3];//颜色
                pic_temp_data[4] = data[4];//文件总大小
                pic_temp_data[5] = data[5];//文件总大小
                pic_temp_data[6] = data[6];//文件总大小
                pic_data_trans_deal(pic_temp_data,7);

            }
            else if(data[1] == 0x01) {
                ///开始发送
                //将收到的数据转发给7014,收到7014回复命令后再回复APP开始传输下一包
                // line_inf
                memset(pic_temp_data,0x00,sizeof(pic_temp_data));
                pic_temp_data[0] = 0x5A;
                pic_temp_data[1] = 0x01;
                pic_temp_data[2] = pic_type;//00壁纸，01锁屏皮质
                pic_temp_data[3] = data_pack_cnt>>24&0xFF;
                pic_temp_data[4] = data_pack_cnt>>16&0xFF;
                pic_temp_data[5] = data_pack_cnt>>8 &0xFF;
                pic_temp_data[6] = data_pack_cnt&0xFF;
                u16 cur_pack_len = (data[2]<<8)|data[3];
                printf("cur_pack_len:%d\n",cur_pack_len);
                memcpy(pic_temp_data+7,data+4,cur_pack_len);
                pic_data_trans_deal(pic_temp_data,cur_pack_len+7);
                data_pack_cnt++;
            }
            else if(data[1] == 0x02) {
                ///发送完成
                //通知7014完成数据传输,收到7014回复命令后再回复APP完成传输
                //清楚正在进行图片传输标志，恢复其它串口数据发送
                // line_inf
                memset(pic_temp_data,0x00,sizeof(pic_temp_data));
                pic_temp_data[0] = 0x5A;
                pic_temp_data[1] = 0x02;
                pic_data_trans_deal(pic_temp_data,2);

                send_wakeup_cmd_fun();
                top_layout_icon_status_sync_init();
                update_to_app_fun_init();
            } else {
                //异常
                r_printf("USER_CMD_LOCK_SCREEN_WALLPAPER 异常");
                pic_data_rsp_timeout_cb(NULL);
            }

            tmp_send_buf[1] = data[1];
            tmp_send_buf[2] = is_success;
            tmp_send_buf[3] = err_code;
            int crc16_t = CRC16(tmp_send_buf, 4);
            tmp_send_buf[4] = (crc16_t>>8)&0xFF;
            tmp_send_buf[5] = crc16_t&0xFF;

g_printf("---> tmp_send_buf:");
put_buf(tmp_send_buf, 6);
            memcpy(pic_send_buf,tmp_send_buf,6);
            pic_send_buf[6] = OpCode;
            pic_send_buf[7] = OpCode_SN;

            if(!pic_rsp_timeout_id) {
                pic_rsp_timeout_id = sys_timeout_add(NULL,pic_data_rsp_timeout_cb,8000);
            }
            break;
            
        case USER_CMD_MIC_EFFECT:
            r_printf("USER_CMD_MIC_EFFECT");
            if((data[1] == 0xFF)&&(len == 2)) {
                tmp_send_buf[0] = USER_CMD_MIC_EFFECT;
                tmp_send_buf[1] = u_effect_loop_mode_get();
                tmp_send_buf[2] = get_cur_mic_vol();
                tmp_send_buf[3] = u_effect_get_accompaniment();
                tmp_send_buf[4] = get_cur_vocal_switch();
                tmp_send_buf[5] = get_cur_mic_switch();
            }
            if((data[1] != 0xFF)&&(len == 6)) {
                tmp_send_buf[0] = USER_CMD_MIC_EFFECT;
                tmp_send_buf[1] = data[1];
                tmp_send_buf[2] = data[2];
                tmp_send_buf[3] = data[3];
                tmp_send_buf[4] = data[4];
                tmp_send_buf[5] = data[5];
                
                memcpy(&effect_data, data+1, sizeof(effect_data));
                put_buf(&effect_data, 5);
                app_task_put_key_msg(KEY_MIC_EFFECT_CMD_DEAL,0);
            }
            // rcsp_user_cmd_send(tmp_send_buf, sizeof(tmp_send_buf));
            #if 1 // SK68PRO_APP_ENABLE
            //需要用 rcsp_user_cmd_send 回复，APP端才能收到
            rcsp_user_cmd_send(tmp_send_buf, 6/*sizeof(tmp_send_buf)*/);
            #endif
            JL_CMD_response_send(OpCode, JL_PRO_STATUS_SUCCESS, OpCode_SN, tmp_send_buf, 6/*sizeof(tmp_send_buf)*/);
            break;

        ///zyc 2024-11-18 APP自定义灯效
        case USER_CMD_RGB_VALUE:
            r_printf("USER_CMD_RGB_VALUE");
            // 1、App查询当前灯光（07FF）；//设备收到该指令主动进行上报
            // 示例：
            //     发送：07FF
            //     回复：070105FF0000（固定头，灯光开关状态，自定义灯效，R，G，B）注：FF0000对应为红色
            // 2、App设置当前灯光
            // 示例：
            //     发送：070105FF0000（固定头，灯光开关状态，自定义灯效，R，G，B）注：设置时，开关状态一定是开（0x01），APP端做判断
            //     回复：070105FF0000（固定头，灯光开关状态，自定义灯效，R，G，B）
            // 3、BT回复或上报设备模式
            // 示例：
            //     回复：070105FF0000（固定头，灯光开关状态，自定义灯效，R，G，B）回复命令的携带的RGB数据都是自定义效果的
            // 数据说明	字段名	数据类型	长度（Byte）	     值	                           说明
            //     light	   UInt8	   1	      关：0x00，开：0x01	              灯光开关状态
            //     effect	   UInt8	   1	      0x00-0x05 其中0x05是自定义	        灯光效果
            //     color	   UInt8	   3	      R（0-255），G（0-255），B（0-255）	灯光颜色
            
            tmp_send_buf[0] = USER_CMD_RGB_VALUE;
            tmp_send_buf[1] = data[1];
            tmp_send_buf[2] = data[2];
            tmp_send_buf[3] = data[3];
            tmp_send_buf[4] = data[4];
            tmp_send_buf[5] = data[5];
            if((data[1] == 0xFF) && (len == 2)) {
                tmp_send_buf[0] = USER_CMD_RGB_VALUE;
                tmp_send_buf[1] = get_rgb_sw();
                tmp_send_buf[2] = get_rgb_mode_normal_index();
                tmp_send_buf[3] = app_rgb_data.r;
                tmp_send_buf[4] = app_rgb_data.g;
                tmp_send_buf[5] = app_rgb_data.b;
            }
            // rcsp_user_cmd_send(tmp_send_buf, sizeof(tmp_send_buf));
            #if 1 // SK68PRO_APP_ENABLE
            //需要用 rcsp_user_cmd_send 回复，APP端才能收到
            rcsp_user_cmd_send(tmp_send_buf, 6/*sizeof(tmp_send_buf)*/);
            #endif
            JL_CMD_response_send(OpCode, JL_PRO_STATUS_SUCCESS, OpCode_SN, tmp_send_buf, 6/*sizeof(tmp_send_buf)*/);

            if(data[1] != 0xFF) {
                app_rgb_data.rgb_sw   = data[1];
                app_rgb_data.rgb_mode = data[2];
                if(5 == tmp_send_buf[2]){//自定义模式才保存下发的RGB值
                    app_rgb_data.r        = data[3];
                    app_rgb_data.g        = data[4];
                    app_rgb_data.b        = data[5];
                }
                app_task_put_key_msg(KEY_RGB_MODE_APP,0);
            }
            break;

        case USER_CMD_COUNTDOWM_TIME:
            r_printf("USER_CMD_COUNTDOWM_TIME");
            // "1、App查询当前定时关机（08FF）；//设备收到该指令主动进行上报
            // 示例：
            //     发送：08FF
            //     回复：080404（固定头，04时，04分）注：小时0-9    分0-59
            // 2、App设置当前定时关机
            // 示例：
            //     发送：080404（固定头，04时，04分）
            //     回复：080404（固定头，04时，04分）
            // 3、BT回复或上报设备模式
            // 示例：
            //     回复：080404"	

            tmp_send_buf[0] = USER_CMD_COUNTDOWM_TIME;
            tmp_send_buf[1] = data[1];
            tmp_send_buf[2] = data[2];
            //g_tPrj.var.shutdowm_time 单位是秒
            if(data[1] == 0xFF) {
                tmp_send_buf[0] = USER_CMD_COUNTDOWM_TIME;
                tmp_send_buf[1] = (g_tPrj.var.shutdowm_time / 60) / 60;
                tmp_send_buf[2] = (g_tPrj.var.shutdowm_time / 60) % 60;
            }
            // rcsp_user_cmd_send(tmp_send_buf, sizeof(tmp_send_buf));
            #if 1 // SK68PRO_APP_ENABLE
            //需要用 rcsp_user_cmd_send 回复，APP端才能收到
            rcsp_user_cmd_send(tmp_send_buf, 3/*sizeof(tmp_send_buf)*/);
            #endif
            JL_CMD_response_send(OpCode, JL_PRO_STATUS_SUCCESS, OpCode_SN, tmp_send_buf, 3/*sizeof(tmp_send_buf)*/);
            
            if(data[1] != 0xFF) {
                g_tPrj.var.shutdowm_time = (data[1] * 60 + data[2]) * 60;
            }
            break;
        /***/

        ///zyc 2024-12-09
        case USER_CMD_EQ_MODE:
            r_printf("USER_CMD_EQ_MODE");
            // 1、App查询当前EQ模式（09FF）；//设备收到该指令主动进行上报
            // 2、BT回复或上报设备模式。（如上报当前为TF卡模式：0401）		
            if(len == 2){
                int cur_eq_mode = data[1];
                if(data[1] == 0xFF) {//收到04FF，主动上报
                    cur_eq_mode = eq_mode_get_cur();
                    tmp_send_buf[0] = USER_CMD_EQ_MODE;
                    tmp_send_buf[1] = cur_eq_mode;
                }
                // rcsp_user_cmd_send(tmp_send_buf, sizeof(tmp_send_buf));
                #if 1 // SK68PRO_APP_ENABLE
                //需要用 rcsp_user_cmd_send 回复，APP端才能收到
                rcsp_user_cmd_send(tmp_send_buf, 2/*sizeof(tmp_send_buf)*/);
                #endif
                JL_CMD_response_send(OpCode, JL_PRO_STATUS_SUCCESS, OpCode_SN, tmp_send_buf, 2/*sizeof(tmp_send_buf)*/);
            }
            else{
                printf("USER_CMD_EQ_MODE 数据长度应该是2个");
            }
            break;
        /***/

        default:
            break;
        }
    }

#if 0
    ///以下是发送测试代码
    u8 test_send_buf[] = {0x04, 0x05, 0x06};
    // rcsp_user_cmd_send(test_send_buf, sizeof(test_send_buf));
#endif
}


//*----------------------------------------------------------------------------*/
/**@brief    rcsp自定义命令数据发送接口
   @param    data:数据， len:数据长度
   @return
   @note	 二次开发需要增加自定义命令，通过JL_OPCODE_CUSTOMER_USER进行扩展，
  			 不要定义这个命令以外的命令，避免后续SDK更新导致命令冲突
*/
/*----------------------------------------------------------------------------*/
JL_ERR rcsp_user_cmd_send(u8 *data, u16 len)
{
    ///zyc 2024-11-13 没有连接APP，则不发送数据
    if(0 == get_rcsp_connect_status()){
        return JL_ERR_SEND_NOT_READY;
    }
    /***/

    //自定义数据接收
    // printf("%s:", __FUNCTION__);
    r_printf("发送数据:");
    put_buf(data, len);
    return JL_CMD_send(JL_OPCODE_CUSTOMER_USER, data, len, 0);
}
// ///*< JL_CMD、JL_CMD_response、JL_DATA、JL_DATA_response packet send functions>*/
// JL_ERR JL_CMD_send(u8 OpCode, u8 *data, u16 len, u8 request_rsp);
// JL_ERR JL_CMD_response_send(u8 OpCode, u8 status, u8 sn, u8 *data, u16 len);
// JL_ERR JL_DATA_send(u8 OpCode, u8 CMD_OpCode, u8 *data, u16 len, u8 request_rsp);
// JL_ERR JL_DATA_response_send(u8 OpCode, u8 status, u8 sn, u8 CMD_OpCode, u8 *data, u16 len);
    // JL_NOT_NEED_RESPOND = 0,
    // JL_NEED_RESPOND,
// JL_CMD_response_send(OpCode, JL_PRO_STATUS_SUCCESS, OpCode_SN, tmp_send_buf, sizeof(tmp_send_buf));

#endif
