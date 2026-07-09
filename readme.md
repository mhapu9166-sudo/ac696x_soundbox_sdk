# AC696N Soundbox SDK 修改记录

**分支**: `sdk_1.7.0`
**日期**: 2026-07-09
**修改人**: liangzhuokun@zh-jieli.com

---

## 修改概述

本次修复蓝牙连接时，无法获取请求密钥

---

## 详细修改清单

### 1. . 蓝牙配对参数与事件日志优化

**文件**: [bt.c](../apps/soundbox/task_manager/bt/bt.c)

| 修改点 | 修改前 | 修改后 | 说明 |
|--------|--------|--------|------|
| 简单配对参数 | `__set_simple_pair_param(3, 0, 2)` | `__set_simple_pair_param(1, 0, 1)` | 调整 IO 能力和认证需求参数 |
| IO Capability 事件日志 | `log_info("...\n")` | `log_info("... %x\n", bt->value)` | 增加打印 HCI 事件值，便于调试 |
| User Confirmation 事件日志 | `log_info("...\n")` | `log_info("... %d\n", bt->value)` | 增加打印 HCI 事件值，便于调试 |

---

### 2. 更新蓝牙底层调试库

| 文件 | 说明 |
|------|------|
| [btctrler.a](../include_lib/liba/br25/btctrler.a) | 蓝牙控制器库更新（6.19MB → 6.24MB） |
| [btstack.a](../include_lib/liba/br25/btstack.a) | 蓝牙协议栈库更新（2.23MB → 2.36MB） |

---

### 4. 对应的库文件（user_doc）

| 文件 | 说明 |
|------|------|
| [btctrler_696_debug_202607091538.zip](btctrler_696_debug_202607091538.zip) | 蓝牙控制器 debug 库归档（2026-07-09 15:38） |
| [btstack_696_170_debug202607091600.zip](btstack_696_170_debug202607091600.zip) | 蓝牙协议栈 debug 库归档（2026-07-09 16:00） |

---

