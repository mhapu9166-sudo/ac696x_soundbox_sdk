# BIP (Basic Imaging Profile) 补丁说明文档

## 一、功能概述

BIP (Basic Imaging Profile) 是蓝牙经典协议中的图像传输规范，用于在蓝牙设备间传输图像数据。

本补丁在 Soundbox SDK 中实现了 **通过 AVRCP 获取手机端当前播放歌曲的封面图片** 功能，将手机推送的音乐封面图片保存到本地存储（SD 卡或 Flash），供 UI 显示使用。

---

## 二、涉及文件

| 文件路径 | 修改说明 |
|---------|---------|
| `apps/common/config/bt_profile_config.c` | SDP 记录配置、profile 开关、L2CAP ERTM 使能 |
| `apps/soundbox/board/br25/board_ac696x_demo/board_ac696x_demo_cfg.h` | 板级配置：开启 BIP profile 宏 |
| `apps/soundbox/task_manager/bt/bt.c` | 注册音乐信息回调 |
| `apps/soundbox/task_manager/bt/bt_event_fun.c` | BIP 核心逻辑实现（数据接收、文件写入） |

**注意：** 本补丁仅涉及 `apps/` 目录，不包含 `lib/` 和 `include_lib/` 的改动。`include_lib/btstack/avctp_user.h` 中已存在 `USER_CTRL_BIP_GET_IMAGE` 等命令定义（无需修改）。

---

## 三、修改详情

### 3.1 `apps/common/config/bt_profile_config.c` — 协议配置层

#### 3.1.1 新增 SDP 声明

```c
extern const u8 sdp_avctp_ct_service_data_browsing[];
```

声明带 Browsing Channel 的 AVCTP SDP 服务数据，BIP 需要通过 browsing channel 传输图片数据。

#### 3.1.2 AVCTP SDP Record 条件编译

```c
#if (defined USER_SUPPORT_PROFILE_BIP && (USER_SUPPORT_PROFILE_BIP==1))
u8 bip_profile_support = 1;
SDP_RECORD_HANDLER_REGISTER(arp_ct_sdp_record_item) = {
    .service_record = (u8 *)sdp_avctp_ct_service_data_browsing,
    .service_record_handle = 0x00010002,
};
#else
// 原始不带 browsing 的 SDP record
#endif
```

```c
u8 l2cap_support_ertm_enable = 1;
```

当 `USER_SUPPORT_PROFILE_BIP=1` 时：
- 设置 `bip_profile_support = 1` 开启 BIP profile
- 设置 `l2cap_support_ertm_enable = 1` 使能 L2CAP ERTM（增强重传模式），BIP 图片大数据量传输需要 ERTM 支持
- 注册带 Browsing Channel 支持的 SDP record

#### 3.1.3 more_avctp_cmd_support 条件扩展

```c
// 原始
#if ((RCSP_ADV_EN || SMART_BOX_EN) && JL_EARPHONE_APP_EN)
// 修改后
#if (((RCSP_ADV_EN || SMART_BOX_EN) && JL_EARPHONE_APP_EN) || USER_SUPPORT_PROFILE_BIP)
```

BIP 场景下也需要启用扩展 AVCTP 命令支持（如获取歌曲信息等 vendor dependent command）。

---

### 3.2 `apps/soundbox/board/br25/board_ac696x_demo/board_ac696x_demo_cfg.h` — 板级配置

```c
#define USER_SUPPORT_PROFILE_BIP 1
```

在 demo 板级配置的 profile 开关区域增加 BIP 宏定义。**这是编译 BIP 功能的入口开关**，若使用其他板级配置（如 `board_ac696x_btbox` 等），需要在对应 `board_xxx_cfg.h` 中同样添加此宏。

---

### 3.3 `apps/soundbox/task_manager/bt/bt.c` — BT 任务初始化

```c
void bredr_handle_register()
{
    // ...
#if (USER_SUPPORT_PROFILE_BIP)
    bt_music_info_handle_register(user_get_bt_music_info);
#endif
    // ...
}
```

注册音乐信息回调 `user_get_bt_music_info`，用于接收手机推送的歌曲元数据（包括封面图片 ID）。

---

### 3.4 `apps/soundbox/task_manager/bt/bt_event_fun.c` — BIP 核心实现

#### 3.4.1 图片 ID 变化检测

```c
u8 music_id_7[255] = {0};

void user_get_bt_music_info(u8 type, u32 time, u8 *info, u16 len)
{
    if ((info != NULL) && (len != 0)) {
        if (type == 7) {  // type=7 为 playing time / image ID
            if (memcmp(music_id_7, info, len) != 0) {
                printf(">>>>>>>>>>>>>>>>>>>>>>>>>get image\n");
                user_send_cmd_prepare(USER_CTRL_BIP_GET_IMAGE, 0, NULL);
            }
            memcpy(music_id_7, info, len);
        }
    }
}
```

- 通过对比 `music_id_7` 缓存判断封面图片是否变化
- 变化时发送 `USER_CTRL_BIP_GET_IMAGE` 命令请求获取新图片
- `type == 7` 对应 AVRCP playing time 字段，手机端通过此字段携带图片唯一 ID

#### 3.4.2 配置项

```c
#define BIP_FILE_PATH       "storage/sd0/C/musicbgp.jpg"      // 存储到 SD 卡
// #define BIP_FILE_PATH    "storage/virfat_flash/C/musicbgp.jpg" // 存储到 Flash UI 资源区
#define BIP_FILE_PATH_TMP   "storage/virfat_flash/C/mbgtmp.jpg"
#define BIP_FILE_NAME       "musicbgp.jpg"
```

| 宏 | 说明 |
|----|------|
| `BIP_FILE_PATH` | 最终保存路径（默认 SD 卡） |
| `BIP_FILE_PATH_TMP` | 临时文件路径（Flash） |
| `BIP_FILE_NAME` | 文件名 |

#### 3.4.3 数据状态枚举

```c
enum {
    BIP_DATA_STATUS_START    = 0x01,  // 开始包
    BIP_DATA_STATUS_CONTINUE,         // 继续包（中间包）
    BIP_DATA_STATUS_STOP,             // 结束包
    BIP_DATA_STATUS_ERR,              // 错误包
};
```

#### 3.4.4 文件状态枚举

```c
enum {
    BIP_FILE_STATUS_ERR,     // 文件不存在
    BIP_FILE_STATUS_OK,      // 文件存在
    BIP_FILE_STATUS_UPDATE,  // 文件更新中
};
```

#### 3.4.5 文件信息结构体

```c
struct bip_file_info {
    FILE *fp;                    // 文件句柄
    volatile s8 file_status;     // 文件状态
    void(*callback)(void);       // 传输完成回调
};
```

#### 3.4.6 接口函数

| 函数 | 说明 |
|------|------|
| `bip_file_path_get()` | 获取图片文件路径 |
| `bip_file_tmp_path_get()` | 获取临时文件路径 |
| `bip_file_name_get()` | 获取文件名 |
| `bip_file_status_get()` | 获取当前文件状态 |
| `bip_file_set_callback(cb)` | 设置传输完成回调 |

#### 3.4.7 核心处理函数 `bip_rx_data_handle()`

```c
void bip_rx_data_handle(u8 *packet, u16 body_len, u32 length, u8 bip_data_status)
```

**处理流程：**

```
START（第一包）
  ├── 删除旧文件（如果存在）
  ├── 创建新文件（w+）
  └── 写入第一包数据

CONTINUE（中间包）
  └── 追加写入数据

STOP（结束包）
  ├── 追加写入最后数据
  ├── 关闭文件
  ├── 更新状态为 BIP_FILE_STATUS_OK
  └── 触发回调通知上层

ERR（错误包）
  └── 打印错误信息
```

**参数说明：**

| 参数 | 类型 | 说明 |
|------|------|------|
| `packet` | `u8*` | 数据包内容指针 |
| `body_len` | `u16` | 当前包数据长度 |
| `length` | `u32` | 整个图片大小（仅 iOS 在第一包返回） |
| `bip_data_status` | `u8` | 数据包状态（见上述枚举） |

---

## 四、编译宏配置

要在工程中启用 BIP 功能，需要在板级或工程配置中定义：

```c
#define USER_SUPPORT_PROFILE_BIP  1
```

依赖的外部声明（无需修改，`include_lib/btstack/avctp_user.h` 已有）：

```c
USER_CTRL_BIP_CONNECTION,       // BIP 连接
USER_CTRL_BIP_DISCONNECTION,    // BIP 断开
USER_CTRL_BIP_GET_IMAGE,        // 获取图片命令
```

---

## 五、数据流程图

```
手机（Source）                      Soundbox（Sink）
    |                                    |
    |--- AVRCP Browsing Channel -------->|
    |    (歌曲信息 / 图片 ID)             |
    |                                    |
    |                              user_get_bt_music_info()
    |                              检测 type==7 ID 变化
    |                                    |
    |                              user_send_cmd_prepare(
    |                                USER_CTRL_BIP_GET_IMAGE)
    |                                    |
    |<--- BIP Image Pull Request --------|
    |                                    |
    |--- 图片数据包 (分包传输) --------->|
    |    START / CONTINUE / STOP         |
    |                                    |
    |                              bip_rx_data_handle()
    |                              写入文件系统
    |                                    |
    |                              回调通知 UI 刷新
```

---

## 六、使用示例

### 6.1 开启 BIP 功能

在板级头文件中添加：

```c
#define USER_SUPPORT_PROFILE_BIP  1
```

### 6.2 设置传输完成回调

```c
void on_bip_image_ready(void)
{
    // 图片已保存到 BIP_FILE_PATH，可刷新 UI
    printf("music cover image ready!\n");
}

void bip_init(void)
{
    bip_file_set_callback(on_bip_image_ready);
}
```

### 6.3 检查文件状态

```c
if (bip_file_status_get() == BIP_FILE_STATUS_OK) {
    // 文件已就绪，可以使用
    u8 *path = bip_file_path_get();
    // 加载图片到 UI...
}
```

---

## 七、注意事项

1. **存储路径**：默认存储到 SD 卡 `storage/sd0/C/musicbgp.jpg`，若设备无 SD 卡需改为 Flash 路径
2. **平台兼容性**：图片大小参数 `length` 仅 iOS 在第一包返回，Android 不一定支持
3. **分包传输**：图片数据通过 AVRCP Browsing Channel 分包传输，大图片可能需要较长时间
4. **线程安全**：`bip_file` 结构体使用 `volatile` 修饰，但多任务环境下建议加互斥保护
5. **错误处理**：错误场景仅打印错误信息，未做重试逻辑，上层可根据需要添加

---

## 八、版本信息

- **日期**：2026/07/31
- **基线**：AC696N_SOUNDBOX_SDK_1.7.0
- **适用芯片**：AC696N / BR25 系列
