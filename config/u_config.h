//自定义打印控制 影响使用u_debug.h中声明的打印接口
/**
 * @brief 项目功能配置
 * 避免不同项目使用同一个u_config.h文件相互影响，该文件复制一份放入application上一次目录 
 */

#define U_DEBUG 1
#ifndef CONFIG_DEBUG_U
#define CONFIG_DEBUG_U(x)         (x & U_DEBUG)
#endif

#define U_UART_TASK_1   "uart_task_1"
#define U_UART_TASK_2   "uart_task_2"

#ifdef R_UP

#define VDDIO_AD                        (0x3ffL)
#define ADKEY_NO_R                      (-1)
#define ADKEY_VOLTEND_NULL              VDDIO_AD//空阻值取的ad值
#define ADKEY_R_UP                      (R_UP)//上拉电阻
#define GET_ADKEY_AD_UP(r,up)           ((r!=ADKEY_NO_R)?(VDDIO_AD * r   /(r+up)):VDDIO_AD)//按键阻值换算成ad值
#define GET_ADKEY_VOLTAGE(a,b)          ((a + b) / 2)//平均值

#define ADKEY_VOLTAGE_UP(a,b,up)        GET_ADKEY_VOLTAGE(GET_ADKEY_AD_UP(a,up),GET_ADKEY_AD_UP(b,up))//两电阻ad值的平均值 需要传上拉电阻值
#define ADKEY_VOLTAGE(a,b)              ADKEY_VOLTAGE_UP(a,b,ADKEY_R_UP)//两电阻ad值的平均值 默认ADKEY_R_UP上拉电阻值

#endif

//mic 检测类型
#define U_MIC_CHECK_IO      1//IO口检测
#define U_MIC_CHECK_SERIAL  2//串口检测 需要开串口模块

//INFO READ 模块使能 读取外部配置
// #define U_INFO_READ_EN

//PA 模块 使能
// #define U_PA_MODE_EN

//LAMP 模块 使能 8k
#define U_RGB_MODE_EN

//SERIAL 模块 使能 <4K
// #define U_SERIAL_MODE_EN

//EFFECT 模块 使能
// #define U_EFFECT_MODE_EN

//MIC
#define U_MIC_SERIAL_EN
// #define U_MIC_IO_EN

//VBAT 模块 使能 <4K
// #define U_VBAT_MODE_EN

//MAINTENANCE 模块 使能 <4K
// #define U_MAINTENANCE_MODE_EN

//KNOB 模块 使能 <4K
// #define U_KNOB_MODE_EN

//SPECTRUM 模块 使能 <4K
// #define U_SPECTRUM_EN

//LINEIN 模块
// #define U_LINEIN_EN

//LED 模块
// #define U_LED_EN

