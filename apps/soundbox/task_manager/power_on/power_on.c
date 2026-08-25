#include "system/includes.h"
#include "media/includes.h"
#include "app_config.h"
#include "tone_player.h"
#include "asm/charge.h"
#include "app_charge.h"
#include "app_main.h"
#include "ui_manage.h"
#include "vm.h"
#include "app_chargestore.h"
#include "user_cfg.h"
#include "ui/ui_api.h"
#include "app_task.h"
#include "key_event_deal.h"
#include "dev_manager.h"
#include "dev_reg.h"
#include "inside_norflash.h"


#define LOG_TAG_CONST       APP_IDLE
#define LOG_TAG             "[APP_IDLE]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
/* #define LOG_DUMP_ENABLE */
#define LOG_CLI_ENABLE
#include "debug.h"


static void  lcd_ui_power_on_timeout(void *p)
{
#if (TCFG_SPI_LCD_ENABLE)
    /* sys_key_event_enable(); */
    /* logo_time = timer_get_ms(); */
    /* while (timer_get_ms() - logo_time <= 2 * 1000) { //显示开机logo */
    /* os_time_dly(10); */
    /* } */

    UI_HIDE_WINDOW(ID_WINDOW_POWER_ON);
    UI_SHOW_WINDOW(ID_WINDOW_MAIN);
#if TCFG_APP_BT_EN
    app_task_switch_to(APP_BT_TASK);
#else
    app_task_switch_to(APP_MUSIC_TASK);
#endif
#endif

}

static void  lcd_ui_power_on()
{
#if (TCFG_SPI_LCD_ENABLE)
    int logo_time = 0;
    UI_SHOW_WINDOW(ID_WINDOW_POWER_ON);
    sys_timeout_add(NULL, lcd_ui_power_on_timeout, 1000);
#endif
}

void format_inside_flash(void){
    int ret=0;
    // __dev_manager_del(FATFS_IN_FLASH_DEV_LOGO);
    struct __dev_reg *p = __dev_manager_get(FATFS_IN_FLASH_DEV_LOGO);
    extern struct norflash_sfc_dev_platform_data norflash_norfs_inside_dev_data;
    struct norflash_sfc_dev_platform_data *dev = &norflash_norfs_inside_dev_data;
    if(p&&p->storage_path&&dev){
    	DBG("p->root_path=%s, p->fs_type=%s, dev->size=%d  size=%dK\n", p->root_path, p->fs_type, dev->size, dev->size/1024);
        
        wdt_disable();
    	ret=f_format(p->root_path, p->fs_type, 512);
        wdt_enable();
    	if(!ret){
    		printf("format fat_in success\n");
            mount(p->name, p->storage_path, p->fs_type, 3, NULL);
            // dev_manager_set_valid_by_logo(p->logo, 1);
    	}else{
    		printf("format fat_in fail\n");
    	}
    }
}

#define USER_TEST_FILE_PATH "storage/fat_in/C/55.txt"
// #define USER_TEST_FILE_PATH "storage/sd0/C/55.txt"
// Flash 文件读写测试 — 必须在任务主循环中调用（栈浅），不要在回调中调用（栈深会溢出）
void flash_test_write(void){
    int count = 0;
    u32 file_len = 0;
    int ret=0;
    char buf[128]={0};


    // format_inside_flash();

    strcpy(buf, USER_TEST_FILE_PATH);
    syscfg_read(CFG_USER_INDEX_COUNT,&count, sizeof(count));
    y_printf("---------%s-------count=%d\n",USER_TEST_FILE_PATH, count);

    FILE *file = NULL;
    file = fopen(USER_TEST_FILE_PATH, "w+r");
    if (file == NULL) {
        r_printf("fopen %s failed\n", USER_TEST_FILE_PATH);
        return;
    }
    file_len = flen(file);
    r_printf("file_len=%d\n", file_len);

    memset(buf, 0, sizeof(buf));
    sprintf(buf, "cn=%d sys=%dms", count, sys_timer_get_ms());

    ret = fseek(file, file_len, SEEK_SET);
    g_printf("fseek  ret=%d\n",ret);
    ret = fwrite(file, buf, strlen(buf));
    r_printf("fwrite %s success, ret=%d\n", buf, ret);


    memset(buf, 0, sizeof(buf));
    fseek(file, file_len, SEEK_SET);
    ret=fread(file, buf, ret);
    r_printf("fread %s success, ret=%d\n", buf, ret);


    fclose(file);
    y_printf("fclose %s done\n", buf);
    count++;
    syscfg_write(CFG_USER_INDEX_COUNT,&count, sizeof(count));
    y_printf("=================count=%d\n", count);
}

void u_timer_fun(void*p){
    app_task_put_key_msg(KEY_IN_FILE_TEST, 0);
}

static int power_on_init(void)
{
    // sys_timer_add(NULL,u_timer_fun, 3000);
    // return 0;
    ///有些需要在开机提示完成之后再初始化的东西， 可以在这里初始化
#if (TCFG_SPI_LCD_ENABLE)
    lcd_ui_power_on();//由ui决定切换的模式
    return 0;
#endif

#if TCFG_APP_BT_EN
    app_task_switch_to(APP_BT_TASK);
#else

#if TCFG_USB_APPLE_DOCK_EN //苹果iap协议使用pc模式
    app_task_switch_to(APP_PC_TASK);
#else
    app_task_switch_to(APP_SLEEP_TASK);
    /* app_task_switch_to(APP_PC_TASK); */
    /* app_task_switch_to(APP_MUSIC_TASK); */
    /* app_task_switch_to(APP_IDLE_TASK); */
    /* app_task_switch_to(APP_LINEIN_TASK);//如果带检测，设备不在线，则不跳转 */
#endif

#endif

    return 0;
}

static int power_on_unint(void)
{

    tone_play_stop();
    UI_HIDE_CURR_WINDOW();
    return 0;
}






static int poweron_sys_event_handler(struct sys_event *event)
{
    switch (event->type) {
    case SYS_KEY_EVENT:
        break;
    case SYS_BT_EVENT:
        break;
    case SYS_DEVICE_EVENT:
        break;
    default:
        return false;
    }
    return false;
}


static void  tone_play_end_callback(void *priv, int flag)
{
    int index = (int)priv;

    if (APP_POWERON_TASK != app_get_curr_task()) {
        log_error("tone callback task out \n");
        return;
    }

    switch (index) {
    case IDEX_TONE_POWER_ON:
        // flash I/O 不能在回调上下文中执行（栈太深会溢出）
        // 只设置标志，由主循环在栈最浅时调用 flash_test_write()
        // flash_test_pending = 1;
        power_on_init();
        break;
    }
}


void app_poweron_task()
{
    int msg[32];

    UI_SHOW_MENU(MENU_POWER_UP, 0, 0, NULL);

    int err =  tone_play_with_callback_by_name(tone_table[IDEX_TONE_POWER_ON], 1, tone_play_end_callback, (void *)IDEX_TONE_POWER_ON);
    /* if (err) { //提示音没有,播放失败，直接init流程 */
    /* power_on_init(); */
    /* } */


    while (1) {
        app_task_get_msg(msg, ARRAY_SIZE(msg), 1);
        switch (msg[0]) {
        case APP_MSG_SYS_EVENT:
            if (poweron_sys_event_handler((struct sys_event *)(msg + 1)) == false) {
                app_default_event_deal((struct sys_event *)(&msg[1]));    //由common统一处理
            }
            break;
        default:
            break;
        }

        if (app_task_exitting()) {
            power_on_unint();
            return;
        }
    }

}

