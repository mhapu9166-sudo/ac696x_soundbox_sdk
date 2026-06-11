# BLE HID（HOGP）音乐控制 开发说明

> 方案：AC696N soundbox SDK (release 1.7.0)
> 分支：`feature_1.7.0_custom_ble_hid`
> 代码位置：`apps/common/third_party_profile/jieli/le_custom_hid/`
> 参考教程：[杰理 FAE 蓝牙HID 文档](https://gitee.com/jieli-tech_fae/IOT-AC630N/blob/master/doc/software/蓝牙/蓝牙HID.md)

---

## 1. 功能介绍

本 demo 在 soundbox SDK 上实现 **BLE HID（HID over GATT Profile，HOGP）**，报告描述符使用
**Consumer Page 音乐控制**，设备连接手机后可以作为 BLE 遥控器控制手机的音乐播放：

| 功能 | HID Usage (Consumer Page 0x0C) |
| ---- | ------------------------------ |
| 播放/暂停 | 0xCD Play/Pause |
| 下一曲 | 0xB5 Scan Next Track |
| 上一曲 | 0xB6 Scan Previous Track |
| 停止 | 0xB7 Stop |
| 静音 | 0xE2 Mute |
| 音量+ | 0xE9 Volume Increment |
| 音量- | 0xEA Volume Decrement |

与 EDR HID（`hid_user.c`，走 SDP + L2CAP）不同，BLE HID 走 **GATT HID 服务(0x1812)**，
手机通过订阅 Input Report 特征的 Notify 来接收按键。

---

## 2. 文件组成与改动

| 文件 | 说明 |
| ---- | ---- |
| `apps/common/third_party_profile/jieli/le_custom_hid/le_custom_hid.h` | GATT 数据库 `profile_data`、ATT handle 定义、按键宏、对外 API 声明 |
| `apps/common/third_party_profile/jieli/le_custom_hid/le_custom_hid.c` | HOGP 服务端完整实现（广播、配对、ATT 读写回调、按键发送） |
| `apps/soundbox/log_config/lib_btstack_config.c` | HID demo 使能时 `config_le_sm_support_enable = 1`（BLE HID 必须支持配对加密） |
| `apps/soundbox/board/br25/board_ac696x_demo/board_ac696x_demo_cfg.h` | `TCFG_CUSTOM_BLE_HID_EN = 1`（此前已配置） |

Makefile 无需改动：`le_custom_hid.c` 和其 include 路径在编译列表中本来就存在。

---

## 3. Demo 选择机制（如何被使能）

`apps/common/config/include/bt_profile_cfg.h` 根据板级配置选择 BLE demo：

```c
#elif TCFG_CUSTOM_BLE_HID_EN
#define TCFG_BLE_DEMO_SELECT          DEF_BLE_DEMO_HID
```

- 板级配置 `board_ac696x_demo_cfg.h` 中 `#define TCFG_CUSTOM_BLE_HID_EN  1`；
- 所有 BLE demo 源文件（`le_trans_data.c`、`bt_ble.c`、`le_custom_hid.c`…）内部都用
  `#if (TCFG_BLE_DEMO_SELECT == DEF_BLE_DEMO_XXX)` 包裹，同一时刻只有一个 demo 参与编译，
  互相不会符号冲突。

### 框架调用链

```
蓝牙协议栈初始化
 └─ btstack.a (btstack_main.c)
     └─ ble_profile_init()          ← demo 提供：注册 GATT 数据库/SM/回调
蓝牙初始化完成事件 (bt_event_fun.c: bt_status_init_ok)
 └─ bt_ble_init()                   ← demo 提供：设置蓝牙名、开广播
退出蓝牙任务 (bt_switch_fun.c)
 └─ bt_ble_exit()                   ← demo 提供：关广播/断开
```

因此 demo 必须导出的符号：`ble_profile_init`、`bt_ble_init`、`bt_ble_exit`、
`bt_ble_adv_enable`、`ble_module_enable`、`bt_ble_is_connected`、`ble_app_disconnect`。

---

## 4. GATT 数据库结构

`le_custom_hid.h` 中的 `profile_data[]`（btstack 二进制格式：
`size(2B) | flags(2B) | handle(2B) | uuid | value`），包含 5 个服务：

```
0x0001  GAP 服务 0x1800
        ├─ 0x0003  2a00 Device Name        READ|DYNAMIC   （蓝牙名+"(BLE)"）
        └─ 0x0005  2a01 Appearance         READ|DYNAMIC   （默认键盘 961）
0x0006  HID 服务 0x1812                                    ★ 核心
        ├─ 0x0008  2a4e Protocol Mode      READ|WRITE_WITHOUT_RESPONSE|DYNAMIC
        ├─ 0x000a  2a4d Report (Input)     READ|NOTIFY|DYNAMIC
        │   ├─ 0x000b  2902 CCC            （手机写 0x0001 使能 Notify）
        │   └─ 0x000c  2908 Report Reference = {01, 01}   （report id=1, Input）
        ├─ 0x000e  2a4b Report Map         READ|DYNAMIC   （报告描述符）
        ├─ 0x0010  2a4a HID Information    READ 静态 {11 01 00 03}
        └─ 0x0012  2a4c HID Control Point  WRITE_WITHOUT_RESPONSE|DYNAMIC
0x0013  电池服务 0x180f
        └─ 0x0015  2a19 Battery Level      READ|NOTIFY|DYNAMIC（读真实电量）
0x0017  设备信息服务 0x180a
        └─ 0x0019  2a50 PnP ID             READ 静态（VID=0x05D6 杰理）
```

> 注：电池服务和 PnP ID 不是可选的装饰——部分安卓机型和 iOS 在枚举 HID 设备时
> 会读取它们，缺失可能导致识别异常。

### 报告描述符（音乐控制）

```c
static const u8 hid_report_map_music[] = {
    0x05, 0x0C,        // Usage Page (Consumer)
    0x09, 0x01,        // Usage (Consumer Control)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x01,        //   Report ID (1)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x01,        //   Logical Maximum (1)
    0x75, 0x01,        //   Report Size (1)
    0x95, 0x07,        //   Report Count (7)
    0x09, 0xCD,        //   Play/Pause
    0x09, 0xB5,        //   Scan Next Track
    0x09, 0xB6,        //   Scan Previous Track
    0x09, 0xB7,        //   Stop
    0x09, 0xE2,        //   Mute
    0x09, 0xE9,        //   Volume Increment
    0x09, 0xEA,        //   Volume Decrement
    0x81, 0x02,        //   Input (Data,Var,Abs)
    0x75, 0x01, 0x95, 0x01,
    0x81, 0x03,        //   Input (Const) 填充位
    0xC0,              // End Collection
};
```

Input report 为 **1 字节**，每个 bit 对应一个按键（与 `le_custom_hid.h` 中宏一致）：

```
bit0 播放/暂停  bit1 下一曲  bit2 上一曲  bit3 停止
bit4 静音       bit5 音量+   bit6 音量-   bit7 填充
```

---

## 5. 时序图

### 5.1 初始化与广播

```mermaid
sequenceDiagram
    participant APP as app_main/bt task
    participant STACK as btstack.a(库)
    participant HID as le_custom_hid.c
    participant CTRL as BLE controller

    APP->>STACK: btstack_task_init()
    STACK->>HID: ble_profile_init()
    Note over HID: le_device_db_init()<br/>ble_sm_setup_init(JustWorks+Bonding)<br/>att_server_init(profile_data,...)<br/>注册 HCI/ATT 事件回调
    STACK-->>APP: BT_STATUS_INIT_OK 事件
    APP->>HID: bt_ble_init()  (bt_event_fun.c)
    Note over HID: 取 EDR 蓝牙名 + "(BLE)" 后缀
    HID->>HID: ble_module_enable(1)
    HID->>CTRL: ble_op_set_adv_param(间隔=200ms, ADV_IND)
    HID->>CTRL: ble_op_set_adv_data(Flags+Appearance+UUID 0x1812)
    HID->>CTRL: ble_op_set_rsp_data(蓝牙名)
    HID->>CTRL: ble_op_adv_enable(1)
    Note over CTRL: 开始广播，等待手机连接
```

### 5.2 连接、配对与服务发现（手机侧发起）

```mermaid
sequenceDiagram
    participant PHONE as 手机(Host)
    participant CTRL as BLE controller
    participant HID as le_custom_hid.c

    PHONE->>CTRL: CONNECT_IND(连接请求)
    CTRL-->>HID: HCI_SUBEVENT_LE_CONNECTION_COMPLETE
    Note over HID: 记录 con_handle<br/>ble_op_att_send_init(分配发送RAM)<br/>状态→BLE_ST_CONNECT
    PHONE->>HID: ATT MTU Exchange
    HID-->>PHONE: MTU=64
    rect rgb(235, 244, 255)
    Note over PHONE,HID: SM 配对(Just Works, Bonding)
    PHONE->>HID: Pairing Request
    HID-->>PHONE: Pairing Response (NoInputNoOutput)
    Note over HID: SM_EVENT_JUST_WORKS_REQUEST<br/>→ sm_just_works_confirm()
    PHONE->>HID: 链路加密 + 交换/保存 LTK(绑定)
    Note over HID: HCI_EVENT_ENCRYPTION_CHANGE
    end
    rect rgb(240, 255, 240)
    Note over PHONE,HID: GATT 服务发现与 HID 枚举
    PHONE->>HID: Discover Services/Characteristics
    PHONE->>HID: Read 2a4b Report Map
    HID-->>PHONE: 音乐控制报告描述符(43字节)
    PHONE->>HID: Read 2a4a HID Info / 2a50 PnP ID / 2a19 电量
    PHONE->>HID: Write 2a4d 的 CCC(0x000b) = 0x0001
    Note over HID: att_write_callback:<br/>att_set_ccc_config()<br/>状态→BLE_ST_NOTIFY_IDICATE<br/>发起连接参数更新请求
    end
    HID->>PHONE: L2CAP Conn Param Update Request
    PHONE-->>HID: Accept → CONNECTION_UPDATE_COMPLETE
    Note over PHONE,HID: 至此手机把设备识别为 HID 输入设备
```

### 5.3 音乐按键发送

```mermaid
sequenceDiagram
    participant KEY as 按键扫描/应用层
    participant HID as le_custom_hid.c
    participant PHONE as 手机(Host)

    KEY->>HID: le_hid_music_key_click(HID_MUSIC_KEY_PLAY_PAUSE)
    Note over HID: 检查 con_handle 和 CCC(0x000b)已订阅
    HID->>PHONE: Notify handle=0x000a, data=[0x01] (按下)
    HID->>PHONE: Notify handle=0x000a, data=[0x00] (释放)
    Note over PHONE: 系统解析 Consumer 报告<br/>→ 音乐播放/暂停
    alt 发送失败(缓存满)
        HID-->>KEY: 返回错误码
        Note over HID: ATT_EVENT_CAN_SEND_NOW<br/>唤醒后可重发
    end
```

### 5.4 断开与回连

```mermaid
sequenceDiagram
    participant PHONE as 手机(Host)
    participant HID as le_custom_hid.c
    participant CTRL as BLE controller

    PHONE--xHID: 断开(超距/手机侧关闭)
    CTRL-->>HID: HCI_EVENT_DISCONNECTION_COMPLETE
    Note over HID: con_handle=0<br/>report值/protocol mode 复位<br/>释放ATT发送RAM<br/>状态→BLE_ST_DISCONN
    HID->>CTRL: bt_ble_adv_enable(1) 重新广播
    Note over PHONE: 已绑定的手机回连时<br/>直接用保存的LTK加密,无需重新配对
    PHONE->>HID: 回连 + 加密恢复 + 重写CCC
```

> 若阅读环境不渲染 mermaid，可在 [mermaid.live](https://mermaid.live) 粘贴查看，
> 或用支持 mermaid 的编辑器（VSCode + Markdown Preview Mermaid 插件、Typora 等）。

---

## 6. 开发流程回顾（如何从零实现）

1. **确认 demo 挂载点**
   `bt_profile_cfg.h` 已预留 `DEF_BLE_DEMO_HID`，板级已配 `TCFG_CUSTOM_BLE_HID_EN=1`，
   `le_custom_hid.c` 原来只有空的 `#if` 壳，需要补全实现。

2. **梳理框架依赖**
   - `btstack.a` 链接时需要 `ble_profile_init`（在库内被调用）；
   - `bt_event_fun.c` / `bt_switch_fun.c` 调用 `bt_ble_init` / `bt_ble_exit`；
   - `le_common.h` 已预声明 HOGP 接口 `le_hogp_set_icon` / `le_hogp_set_ReportMap`。

3. **编写 GATT 数据库**
   参考 `trans_data_demo/le_trans_data.h` 的二进制格式，手工构造 HID/电池/DIS 服务，
   flags 低字节为 ATT 属性(READ 0x02 / WWR 0x04 / NOTIFY 0x10)，`0x0100` 为 DYNAMIC
  （值由 `att_read_callback` 动态提供）。

4. **实现服务端逻辑**（整体框架仿照 `le_trans_data.c`）
   - 广播：Flags(0x06) + Appearance + 0x1812 UUID；扫描响应放蓝牙名（EDR 名 + `"(BLE)"` 后缀）；
   - `att_read_callback`：设备名 / Appearance / Report Map / Protocol Mode / 电量 / CCC；
   - `att_write_callback`：CCC 订阅（顺带发起连接参数更新）、Protocol Mode、Control Point；
   - 连接/断开事件维护 `con_handle`，断开自动重新广播；
   - 按键发送：对 Report 特征值 handle 调 `ble_op_att_send_data(..., ATT_OP_AUTO_READ_CCC)`。

5. **打开配对加密**
   BLE HID 规范要求 Report 传输在加密链路上进行，iOS 强制要求配对。
   全局开关 `config_le_sm_support_enable` 原为 0，改为 HID demo 使能时为 1，
   并在 `ble_profile_init` 中 `ble_sm_setup_init(IO_CAPABILITY_NO_INPUT_NO_OUTPUT,
   SM_AUTHREQ_BONDING, 7, TCFG_BLE_SECURITY_EN)`（Just-Works 绑定）。

---

## 7. 对外 API 与使用方法

```c
#include "le_custom_hid.h"

//点击式发送(自动补发按键释放)，常用
le_hid_music_key_click(HID_MUSIC_KEY_PLAY_PAUSE);
le_hid_music_key_click(HID_MUSIC_KEY_NEXT_TRACK);
le_hid_music_key_click(HID_MUSIC_KEY_VOL_UP);

//原始发送(按下/释放分开)，可做长按
le_hid_music_key_send(HID_MUSIC_KEY_VOL_UP);  //按下
le_hid_music_key_send(0);                     //释放

//以下两个接口需在 bt_ble_init 之前调用(如 app_main / bt task 初始化早期)
le_hogp_set_icon(BLE_APPEARANCE_GENERIC_REMOTE_CONTROL); //改手机端显示图标
le_hogp_set_ReportMap(my_map, sizeof(my_map));           //替换报告描述符
```

返回值：`0`(APP_BLE_NO_ERROR) 成功；未连接 / 手机未订阅 Notify(未写 CCC) /
发送缓存满时返回对应错误码（见 `ble_user.h`）。

典型接入方式：在 `apps/soundbox/task_manager/bt/bt_key_func.c` 等按键处理处，
把某个按键消息映射为 `le_hid_music_key_click(...)` 即可。

---

## 8. 验证步骤

1. `make` 编译并烧录；
2. 串口 log 出现 `[LE_HID]***** ble_hid_init******` 及 `adv_data(...)`；
3. 手机（设置→蓝牙）搜索到 "`蓝牙名(BLE)`"，点击连接，接受配对；
4. log 依次出现连接、`write ccc:000b,01`（手机订阅 Report）；
5. 触发 `le_hid_music_key_click(HID_MUSIC_KEY_PLAY_PAUSE)`，手机音乐应播放/暂停；
   也可将 `le_custom_hid.c` 中 `TEST_HID_SEND_EN` 置 1：连接后每 5 秒自动发一次播放/暂停，
   用于无按键环境快速验证；
6. nRF Connect 等工具可查看 0x1812 服务结构、手动读 Report Map 核对描述符。

---

## 9. 常见问题

| 现象 | 排查 |
| ---- | ---- |
| 手机能连上但按键无效 | 手机是否订阅了 Report CCC（log 中 `write ccc:000b,01`）；iOS 需完成配对 |
| iOS 搜索不到/连不上 | 确认 `config_le_sm_support_enable = 1`；删除手机上旧配对记录后重试 |
| 换了报告描述符不生效 | 手机会缓存 GATT/Report Map，需忽略设备重新配对（或换 report id） |
| 发送返回 APP_BLE_NO_WRITE_CCC | 未订阅 Notify，等待手机写 CCC 后再发 |
| 与 RCSP/APP 互斥 | `bt_profile_cfg.h` 中 SMART_BOX/RCSP 优先级高于 HID，注意板级宏不要同时打开 |

---

## 10. 扩展说明

- **增加键值**：在 Report Map 中增加 Usage 并扩大 Report Count/Size，同步修改
  `HID_MUSIC_KEY_xxx` 宏与发送长度（当前 1 字节，`hid_report_value` 同步更新）；
- **多 report（键盘+Consumer）**：在 GATT 数据库中为每个 report id 增加一个
  2a4d 特征（各带 CCC 和 2908 描述符），发送时对相应 handle 发数据；
- **EDR HID 并存**：EDR 侧走 `hid_user.c`（`USER_SUPPORT_PROFILE_HID`），与本 demo
  相互独立，可同时启用。
