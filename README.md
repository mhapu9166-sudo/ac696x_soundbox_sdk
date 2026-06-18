# AC696N SDK — 内置Flash自定义区域（PC管理FAT虚拟文件系统）

## 版本概述

基于 `AC696N_soundbox_sdk_release_1.7.0`，本次提交（`e1696f6`）实现了**内置 NOR Flash 自定义分区 + FAT 虚拟文件系统**功能，使得 PC 端可以通过 USB 直接管理内置 Flash 上的 FAT 文件系统。

### 修改来源

| 贡献者 | 修改内容 |
|--------|----------|
| 潘英培 | 新增 `inside_norflash.c` 文件，实现内置 Flash 分区管理与 FAT 虚拟文件系统 |
| 福勇 | 替换 `system.a` 库，解决文件写入后读取不到数据的问题 |
| 测试接口 | `flash_test_write()` — Flash 文件读写测试函数 |

---

## 一、整体架构

```
┌──────────────────────────────────────────────────────┐
│  PC 端（USB MSD）                                     │
│  通过USB挂载 fat_infs 设备，直接操作内置Flash FAT分区  │
└──────────────────────┬───────────────────────────────┘
                       │ USB Mass Storage
┌──────────────────────▼───────────────────────────────┐
│  dev_manager (设备管理器)                              │
│  - 注册 fat_infs 设备                                  │
│  - 通过 inside_norflash_fat_fs_dev_ops 操作Flash       │
└──────────────────────┬───────────────────────────────┘
                       │
┌──────────────────────▼───────────────────────────────┐
│  inside_norflash.c (内置Flash驱动层)                    │
│  ├─ inside_norflash_fs_dev_ops   (1字节单位读写)       │
│  └─ inside_norflash_fat_fs_dev_ops (512字节单位读写)    │
│       └─ 4KB Cache 优化 (FLASH_CACHE_ENABLE)           │
└──────────────────────┬───────────────────────────────┘
                       │
┌──────────────────────▼───────────────────────────────┐
│  NOR Flash 物理层 (sfc_norflash_api / norflash_write)   │
│  内置 Flash 自定义分区 (由 isd_config.ini 分配)         │
└──────────────────────────────────────────────────────┘
```

---

## 二、ini 文件与代码对应关系

### 2.1 `isd_config.ini` 分区配置

文件位置：`cpu/br25/tools/soundbox/standard/isd_config.ini`

```ini
[RESERVED_EXPAND_CONFIG]
FATFSI_FILE=fat.img;         # 下载时包含的 FAT 镜像文件
FATFSI_ADR=AUTO;             # 工具自动分配起始地址
FATFSI_LEN=512K;             # 分区长度 512KB
FATFSI_OPT=1;                # 下载代码时不擦除该区域（保留数据）
```

| ini 配置项 | 对应代码宏 | 定义位置 | 说明 |
|------------|-----------|---------|------|
| `FATFSI` (配置段名) | `FATFS_IN_FLASH_FILE_NAME "FATFSI"` | [inside_norflash.h:28](apps/common/include/inside_norflash.h#L28) | 分区文件名称，代码通过此名称找到 ini 分配的分区 |
| `FATFSI_LEN=512K` | `TCFG_FAT_INSERT_FLASH_SIZE (512*1024)` | [inside_norflash.h:21](apps/common/include/inside_norflash.h#L21) | 分区大小，两者必须一致 |
| `FATFSI_ADR=AUTO` | `TCFG_FAT_INSERT_FLASH_BASE` (可选，默认由 ini 决定) | [inside_norflash.h:22](apps/common/include/inside_norflash.h#L22) | 起始地址；若 ini 自动分配，代码会从分区文件属性中读取实际地址并校验 |
| `FATFSI_FILE=fat.img` | `fat.img` (524288 bytes) | [cpu/br25/tools/soundbox/standard/fat.img](cpu/br25/tools/soundbox/standard/fat.img) | 初始 FAT 镜像，首次烧录到 Flash 分区 |

### 2.2 地址映射流程

```
isd_config.ini (FATFSI_ADR=AUTO)
        │
        ▼  工具自动分配地址，写入分区文件属性
SDFILE 分区文件 (mnt/sdfile/EXT_RESERVED/FATFSI)
        │
        ▼  代码读取分区文件属性 (fget_attrs)
_norflash_init()  [inside_norflash.c:214]
        │  从 attr.sclust 获取实际地址
        │  sdfile_cpu_addr2flash_addr() 转换
        ▼
pdata->start_addr = 实际 Flash 物理地址
```

### 2.3 设备信息宏定义对应关系

| 宏 | 值 | 定义位置 | 说明 |
|----|-----|---------|------|
| `TCFG_FAT_FLASH_ENABLE` | `ENABLE` | [inside_norflash.h:20](apps/common/include/inside_norflash.h#L20) | 内置 Flash FAT 功能总开关 |
| `FATFS_IN_FLASH_DEV_LOGO` | `"fat_infs"` | [inside_norflash.h:25](apps/common/include/inside_norflash.h#L25) | 设备 logo，用于设备注册表匹配 |
| `FATFS_IN_FLASH_DEV_NAME` | `"fat_infs"` | [inside_norflash.h:26](apps/common/include/inside_norflash.h#L26) | 设备名称，logo 与 name 必须一致才能 mount |
| `FATFS_IN_FLASH_FS_TYPE` | `"fat"` | [inside_norflash.h:27](apps/common/include/inside_norflash.h#L27) | 文件系统类型 (FAT12/16/32) |
| `FATFS_IN_FLASH_FILE_NAME` | `"FATFSI"` | [inside_norflash.h:28](apps/common/include/inside_norflash.h#L28) | **与 ini 中 `FATFSI` 段名对应** |
| `SDFILE_INSIDE_FAT_ROOT_PATH` | `"mnt/sdfile/EXT_RESERVED"` | [inside_norflash.h:29](apps/common/include/inside_norflash.h#L29) | SDFile 挂载点下的扩展保留区路径 |

### 2.4 存储路径拼接规则

```
分区文件完整路径:
  SDFILE_MOUNT_PATH     = "mnt/sdfile"              (来自 app_config.h:79)
+ "/EXT_RESERVED"                                    (SDFILE_INSIDE_FAT_ROOT_PATH)
+ "/" FATFS_IN_FLASH_FILE_NAME = "FATFSI"           (与 ini 段名对应)
───────────────────────────────────────────
= "mnt/sdfile/EXT_RESERVED/FATFSI"

FAT 挂载路径:
  storage_path = "storage/fat_in"                    (dev_reg.c 中配置)
  root_path    = "storage/fat_in/C/"                 (FAT 卷标 C)

USB MSD 可见文件路径示例:
  "storage/fat_in/C/55.txt"                          (测试文件路径)
```

---

## 三、详细修改清单

### 3.1 新增文件

#### `apps/common/device/norflash/inside_norflash.c` (605行)

核心驱动文件，实现了两套设备操作接口：

**数据结构：**
- `norflash_partition` — Flash 分区描述符（名称、起始地址、大小、链表节点、device 句柄）
- 分区链表 `head` — 管理所有已注册的 NOR Flash 分区

**分区管理函数：**
| 函数 | 功能 |
|------|------|
| `norflash_find_part()` | 按名称查找分区 |
| `norflash_new_part()` | 创建新分区并加入链表 |
| `norflash_delete_part()` | 删除分区 |
| `norflash_verify_part()` | 验证分区不重叠 |
| `_norflash_init()` | **关键函数** — 从 ini 分区文件属性读取实际地址并初始化分区 |

**设备操作接口 1 — `inside_norflash_fs_dev_ops`（1字节单位读写）：**
| 操作 | 函数 | 说明 |
|------|------|------|
| init | `norflash_sfc_fs_dev_init` | 初始化，调用 `_norflash_init` |
| open | `norflash_sfc_fs_dev_open` | 打开设备 |
| read | `norflash_sfc_fs_dev_read` | CPU 地址映射 + memcpy 读取 |
| write | `norflash_sfc_fs_dev_write` | 调用 `norflash_write` 写入 |
| ioctl | `norflash_sfc_fs_dev_ioctl` | 支持 PART_INFO、CAPACITY、ERASE_PAGE/SECTOR/BLOCK、无加密读写 |
| close | `norflash_sfc_fs_dev_close` | 关闭设备 |

**设备操作接口 2 — `inside_norflash_fat_fs_dev_ops`（512字节单位读写 + 4K Cache）：**
| 操作 | 函数 | 说明 |
|------|------|------|
| init | `norflash_fat_fs_dev_init` | 同 FS 版本 |
| open | `norflash_fat_fs_dev_open` | 打开时分配 4KB 缓存并预读首扇区 |
| read | `norflash_fat_fs_dev_read` | 先查缓存命中，缺失则回退到 FS 层读取 |
| write | `norflash_fat_fs_dev_write` | 写缓存 + 脏标记，整扇区对齐时直接回写 |
| ioctl | `norflash_fat_fs_dev_ioctl` | 支持 ERASE_SECTOR(512B单位)、FLUSH、CAPACITY(扇区数)、BLOCK_SIZE=512 |
| close | `norflash_fat_fs_dev_close` | 关闭时将脏缓存回写到 Flash |

**4K 缓存机制 (`FLASH_CACHE_ENABLE`)：**
- 维护一个 4KB 缓存缓冲区 `flash_cache_buf`
- 写操作先写入缓存，标记脏位 `flash_cache_is_dirty`
- 定时器 `flash_cache_timer`（60ms 间隔）自动同步脏缓存到 Flash
- 当写入地址对齐到 4096 边界时立即回写
- 关闭设备时强制回写脏缓存

#### `apps/common/include/inside_norflash.h` (53行)

头文件，定义所有配置宏和数据结构：
- 功能开关 `TCFG_FAT_FLASH_ENABLE`
- IOCTL 命令定义 `IOCTL_SFC_NORFLASH_READ_NO_ENC` / `WRITE_NO_ENC`
- 设备信息宏（LOGO、NAME、FS_TYPE、FILE_NAME）
- 平台数据结构 `norflash_sfc_dev_platform_data`
- 简化定义宏 `NORFLASH_SFC_DEV_PLATFORM_DATA_BEGIN/END`
- `sfc_no_enc_wr` 无加密读写参数结构

#### `cpu/br25/tools/soundbox/standard/fat.img` (512KB)

初始 FAT 文件系统镜像，烧录到内置 Flash 的 `FATFSI` 分区。

---

### 3.2 修改文件

#### 设备管理模块

**`apps/common/dev_manager/dev_reg.c`** — 设备注册表
- 新增 `#include "inside_norflash.h"`
- 新增 `FATFS_IN_FLASH` 设备条目：
  ```c
  { "fat_infs", "fat_infs", "storage/fat_in", "storage/fat_in/C/", "fat" }
  ```

**`apps/common/dev_manager/dev_manager.c`** — 设备管理器
- 新增 `__dev_manager_get(char *logo)` 函数：按 logo 名称查找设备注册信息
- `__dev_manager_add()` 增加 mount 调试日志
- `dev_manager_task()` 中：
  - `hidden_file(0)` — 不过滤隐藏文件（PC 管理需要）
  - 新增 FAT flash 设备注册，初始状态设置为无效（USB 插入时才启用）

#### USB 模块

**`apps/common/usb/device/task_pc.c`** — USB PC 任务
- 新增 `#include "inside_norflash.h"` 和 `dev_manager.h`
- `usb_start()` 中：USB 插入时启用 FAT flash 设备 + 注册 MSD 磁盘

**`apps/common/usb/device/msd.c`** — 大容量存储设备
- 新增 `#include "inside_norflash.h"`
- `__get_max_msd_dev()` 中：`TCFG_FAT_FLASH_ENABLE` 时计数 +1

**`include_lib/driver/device/usb/device/msd.h`** — MSD 头文件
- `MAX_MSD_DEV` 从 2 增加到 4（容纳更多存储设备）

#### 板级配置

**`apps/soundbox/board/br25/board_ac696x_demo/board_ac696x_demo.c`**
- 新增 `norflash_norfs_inside_dev_data` 平台数据，指向 `EXT_RESERVED/FATFSI` 分区文件
- `device_table` 中注册 `{ "fat_infs", &inside_norflash_fat_fs_dev_ops, &norflash_norfs_inside_dev_data }`

**`apps/soundbox/board/br25/board_ac696x_demo/board_ac696x_demo_cfg.h`**
- 关闭部分测试功能（LINEIN、FM、RECORD、UI、LVD）以减少资源占用
- `TWFG_APP_POWERON_IGNORE_DEV` 从 4000 改为 4（缩短上电忽略设备时间）
- SD0 端口从 'D' 改为 'A'

#### 应用层 — Flash 测试功能

**`apps/soundbox/task_manager/power_on/power_on.c`** — 开机任务
- 新增 `format_inside_flash()` — 格式化内置 Flash FAT 分区
- 新增 `flash_test_write()` — **Flash 文件读写测试函数**（见下方详细说明）
- 新增 `u_timer_fun()` — 定时器回调，发送 `KEY_IN_FILE_TEST` 按键消息
- `power_on_init()` 中启动 3 秒定时器触发测试
- 注意：`return 0;` 提前返回，后续代码被跳过（仅执行 flash 测试）

**`apps/soundbox/task_manager/app_common.c`** — 公共按键处理
- 新增 `KEY_IN_FILE_TEST` 事件处理，调用 `flash_test_write()`

**`apps/soundbox/include/key_event_deal.h`** — 按键事件定义
- 新增 `KEY_IN_FILE_TEST` 枚举值

#### 系统库和配置文件

**`include_lib/liba/br25/system.a`** — 系统库（福勇修改）
- 修复文件写入后读取不到数据的问题

**`include_lib/system/syscfg_id.h`** — 系统配置 ID
- 新增 `CFG_USER_INDEX_COUNT (48)` — 用于记录 flash 写入次数

**`apps/soundbox/log_config/lib_system_config.c`** — 系统日志配置
- 开启 `config_printf_time` 和 `config_asser`
- 新增 `FATFS_WRITE = 1` — 控制 FATFS 写功能开关
- 新增 `FILT_0SIZE_ENABLE = 0` — 不过滤 0 大小文件
- `FATFS_LONG_NAME_ENABLE` 改为 1 — 支持长文件名

**`apps/soundbox/include/app_config.h`** — 应用配置
- `LIB_DEBUG` 在 Release 模式下也开启（调试需要）

**`include_lib/system/generic/log.h`** — 日志系统
- 注释掉 Release 模式下的日志关闭
- 新增彩色日志宏：`RedBold`、`GreenBold`、`YellowBold`、`BlueBold` 等
- 新增 `DBG(x, ...)` 调试打印宏（自动包含函数名和行号）

**`Makefile`** — 编译系统
- 新增 `apps/common/device/norflash/inside_norflash.c` 到编译源文件列表

#### 链接脚本

**`cpu/br25/sdk.ld`** — 链接脚本
- 将 `usr_timer_const`、`timer_const`、`cbuf_const`、`fm_data_const` 从 movable 区域末尾移到其 code 段之前
- 将 `gpio_ram`、`LED_code`、`LED_const`、`gpio_const_ram` 移到 movable 区域
- 将 `pcm_const`、`audio_dec_pcm_const`、`audio_track_const` 从文件末尾移到其对应 code 段旁边
- 删除 `fm_overlay_movable` 的空引用

#### 分区文件配置

**`apps/soundbox/movable/section.txt`** — Movable 分区描述
- 删除了 1 号分区的 15 个 section 定义（已移到 sdk.ld 中合适位置）

**`cpu/br25/tools/soundbox/standard/isd_config.ini`** — ini 配置文件
- 新增 `FATFSI_FILE`、`FATFSI_ADR`、`FATFSI_LEN`、`FATFSI_OPT` 配置
- 在 `[RESERVED_CONFIG]` 中有注释示例，**实际启用配置在 `[RESERVED_EXPAND_CONFIG]` 段**

---

## 四、flash_test_write() 测试函数

位置：[power_on.c:81](apps/soundbox/task_manager/power_on/power_on.c#L81)

```c
void flash_test_write(void)
```

### 测试流程

```
1. 从 syscfg 读取 count (CFG_USER_INDEX_COUNT)
2. fopen("storage/fat_in/C/55.txt", "w+r")
3. flen() 获取当前文件长度
4. sprintf(buf, "cn=%d sys=%dms", count, sys_timer_get_ms())
5. fseek() 到文件末尾 → fwrite() 追加写入
6. fseek() 回到写入位置 → fread() 读回验证
7. fclose() 关闭文件
8. count++ → syscfg_write() 保存计数
```

### 触发方式
- 开机后 3 秒由 `u_timer_fun()` 定时器发送 `KEY_IN_FILE_TEST` 消息触发
- **注意**：flash I/O 不能在中断/回调上下文中执行（栈太深会溢出），必须在任务主循环中调用

---

## 五、关键设计说明

### 5.1 为什么有两套设备操作接口？

| 接口 | 读写单位 | 用途 |
|------|---------|------|
| `inside_norflash_fs_dev_ops` | 1 字节 | 底层 Flash 操作，被 FAT 层调用 |
| `inside_norflash_fat_fs_dev_ops` | 512 字节（扇区） | FAT 文件系统专用，带 4KB 缓存优化 |

FAT 文件系统以 512 字节扇区为单位操作，但 NOR Flash 物理擦除单位是 4KB。通过 4KB 缓存将多次小扇区写入合并为一次 4KB 擦除+写入，大幅提升性能并减少 Flash 磨损。

### 5.2 USB MSD 工作流程

```
USB 插入 → usb_start()
  ├─ dev_manager_set_valid_by_logo("fat_infs", 1)  // 启用设备
  └─ msd_register_disk("fat_infs", NULL)            // 注册为 MSD 磁盘
       → PC 端出现 USB 磁盘 → 用户可读写文件
  → USB 拔出 → dev_manager_set_valid_by_logo("fat_infs", 0) // 禁用设备
```

### 5.3 ini 分区地址自动匹配

代码不硬编码 Flash 地址，而是：
1. 通过 `pdata->path` 打开 ini 工具创建的分区文件
2. 读取 `attr.sclust` 获取实际地址
3. 转换为 Flash 物理地址
4. 校验地址一致性，不匹配时自动修正

---

## 六、修改文件列表

| 文件 | 类型 | 说明 |
|------|------|------|
| `apps/common/device/norflash/inside_norflash.c` | 新增 | 内置 Flash 分区驱动 (605行) |
| `apps/common/include/inside_norflash.h` | 新增 | 驱动头文件 (53行) |
| `cpu/br25/tools/soundbox/standard/fat.img` | 新增 | FAT 初始镜像 (512KB) |
| `cpu/br25/tools/soundbox/standard/isd_config.ini` | 新增配置 | FATFSI 分区配置 |
| `include_lib/liba/br25/system.a` | 替换 | 修复文件读写问题 |
| `apps/common/dev_manager/dev_manager.c` | 修改 | 新增设备查找、FAT flash 注册 |
| `apps/common/dev_manager/dev_reg.c` | 修改 | 新增设备注册条目 |
| `apps/common/usb/device/task_pc.c` | 修改 | USB 插入时启用 FAT flash MSD |
| `apps/common/usb/device/msd.c` | 修改 | MSD 设备计数支持 FAT flash |
| `include_lib/driver/device/usb/device/msd.h` | 修改 | MAX_MSD_DEV 2→4 |
| `apps/soundbox/board/br25/board_ac696x_demo/board_ac696x_demo.c` | 修改 | 平台数据 + 设备注册 |
| `apps/soundbox/board/br25/board_ac696x_demo/board_ac696x_demo_cfg.h` | 修改 | 功能裁剪与配置调整 |
| `apps/soundbox/task_manager/power_on/power_on.c` | 修改 | flash 测试函数 + 格式化函数 |
| `apps/soundbox/task_manager/app_common.c` | 修改 | 按键处理 |
| `apps/soundbox/include/key_event_deal.h` | 修改 | 新增按键事件 |
| `apps/common/include/norflash.h` | 修改 | 包含 inside_norflash.h |
| `apps/soundbox/include/app_config.h` | 修改 | DEBUG 配置 |
| `apps/soundbox/log_config/lib_system_config.c` | 修改 | FATFS 写/长文件名配置 |
| `include_lib/system/generic/log.h` | 修改 | 彩色日志 + DBG 宏 |
| `include_lib/system/syscfg_id.h` | 修改 | 新增 CFG 配置 ID |
| `Makefile` | 修改 | 新增编译文件 |
| `cpu/br25/sdk.ld` | 修改 | 链接脚本 section 重组 |
| `apps/soundbox/movable/section.txt` | 修改 | 删除已移动的 section |
