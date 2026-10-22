
/*************************************************************
   此文件是 MAP (Message Access Profile) 短信访问应用层处理

   从 earphone SDK 的 bt_message_access.c 移植到 soundbox SDK

   主要功能:
   1. map_event_callback()             - MAP 连接状态回调 (weak 覆盖)
   2. map_notification_msg_handle_v2() - 新短信通知 event-report 解析
   3. map_phone_date_and_time_feedback_v2() - 手机时间响应
   4. map_message_packet_handle()      - 短信列表/内容解析
      - XML  格式: <MAP-msg-listing> 短信列表
      - bMessage 格式: BEGIN:BMSG ... 单条短信详情

   说明:
   - 弱回调函数由 lib/bt_protocol/btstack/Profile/BR_EDR/map.c 调用
   - 编译依赖 lib_mxml.a (mxml_mini)，链接时需加入 LIBS
**************************************************************/

#include "system/includes.h"

#include "app_config.h"
#include "app_main.h"
#include "btstack/avctp_user.h"
#include "btstack/map_xml.h"

#include <stdlib.h>
#include <string.h>

#define LOG_TAG             "[BT_MAP]"
#define LOG_ERROR_ENABLE
#define LOG_INFO_ENABLE
#define LOG_DUMP_ENABLE
#include "debug.h"

#if USER_SUPPORT_PROFILE_MAP

#define MAP_SUPPORT_MESSAGE   1
//全功能需要添加xml库
u8 user_map_support_message = MAP_SUPPORT_MESSAGE; //map 全功能，0 仅支持时间获取
#if MAP_SUPPORT_MESSAGE
/* ====================================================================
 * calloc 兜底
 *
 * br23 走 MMU 堆 (CONFIG_MMU_ENABLE=y) 时，lib/system/mm/mem_heap.c
 * (唯一的 calloc 实现) 不参与编译，而 memory.c 只提供 malloc/free/zalloc，
 * 导致 lib_mxml.a 引用的 calloc 缺失。这里按 earphone 的做法补一个
 * weak 实现：MMU=n 时 mem_heap.c 的强实现优先，本实现被忽略。
 * ==================================================================== */
__attribute__((weak))
void *calloc(unsigned long count, unsigned long size)
{
    void *p;

    p = malloc(count * size);
    if (p) {
        memset(p, 0, count * size);
    }
    return p;
}

/* 单条 bMessage 解析结果 */
typedef struct {
    char version[32];
    char status[32];
    char type[32];
    char folder[128];
    char vcard_name[64];
    char vcard_tel[64];
    char vcard_fn[64];
    char encoding[32];
    char charset[32];
    int  body_length;          /* BBODY LENGTH 字段值 (声明长度) */
    int  body_total_len;       /* MSG 段内正文的累计总长度 */
} bmsg_parsed_t;

/** 消息解析回调：每解析完一条 bMessage 调用一次 */
typedef void (*bmsg_on_msg)(const bmsg_parsed_t *msg, void *user_data);

/** 正文行回调：MSG 段内每行正文调用一次 (不需要时传 NULL) */
typedef void (*bmsg_on_body_line)(const char *line, int line_len, void *user_data);

/**
 * @brief   解析 bMessage 格式数据
 * @param   data      - 原始数据 (无需 null-terminated)
 * @param   len       - 数据长度
 * @param   on_msg    - 每条完整 bMessage 的回调
 * @param   on_body   - 每条正文行回调 (不需要正文时传 NULL)
 * @param   user_data - 透传到回调的用户数据
 * @return  解析到的 bMessage 条数
 */
extern int map_parse_bmessage(u8 *data, u16 len,
                              bmsg_on_msg on_msg,
                              bmsg_on_body_line on_body,
                              void *user_data);
/* ***************************************************************************/
/**
 * @brief   ：MAP连接状态变化回调
 *
 * @参数    ：connected   - 连接状态
 *                           0: 断开连接
 *                           1: OBEX CONNECT成功，MAP会话已建立
 *                           2: 手机不支持MAP（MAP_CMD_NOT_SUPPORT）
 * @参数    ：addr        - 对端蓝牙地址（6字节）
 * @参数    ：op_type     - 触发本次连接的操作类型
 *                           MAP_CMD_GET_INBOX(4) / MAP_CMD_GET_OUTBOX(5) /
 *                           MAP_CMD_GET_SENT(6) / MAP_CMD_GET_DELETED(7) /
 *                           MAP_CMD_GET_DRAFT(8) / MAP_CMD_SET_NOTIFICATION /
 *                           MAP_CMD_GET_TIME
 */
/* ***************************************************************************/
void map_event_callback(u8 connected, u8 *addr, u8 op_type)
{
    switch (connected) {
    case 0:
        log_info("MAP disconnected");
        break;
    case 1:
        log_info("MAP connected (%02X:%02X:%02X:%02X:%02X:%02X) op_type=%d",
                 (unsigned)addr[0], (unsigned)addr[1], (unsigned)addr[2],
                 (unsigned)addr[3], (unsigned)addr[4], (unsigned)addr[5],
                 (int)op_type);
        break;
    case 2:
        log_info("MAP not supported by remote device");
        break;
    default:
        log_info("MAP event unknown: %d", (int)connected);
        break;
    }
}
/* ***************************************************************************/
/**
 * @brief   ：map_notification_msg_handle_v2
 *
 * @参数    ：data      - XML数据
 * @参数    ：len       - 数据长度
 * @参数    ：status    - 数据状态，0: 结束数据  1: 不完整数据需要继续获取
 * @参数    ：msg_handle - 输出: 提取到的消息 handle 字符串
 *
 * @解析    ：MAP-event-report XML格式
 *            <MAP-event-report version="1.0">
 *              <event type="NewMessage" handle="..." folder="..." msg_type="..."
 *                     datetime="..." subject="..." sender_name="..."
 *                     old_folder="..." .../>
 *            </MAP-event-report>
 */
/* ***************************************************************************/
#define MAP_NOTIF_RAM_BUF_SIZE  4096
#pragma bss_seg(".map_notif.bss")
static u8  g_map_notif_buf[MAP_NOTIF_RAM_BUF_SIZE];
static u16 g_map_notif_len;
#pragma bss_seg()
uint16_t map_notification_msg_handle_v2(u8 *data, u16 len, u8 status, u8 *msg_handle)
{
    mxml_node_t *tree;
    mxml_node_t *event_node;
    char *xml_buf = NULL;
    // status=1: 不完整数据，累积到静态缓冲区
    if (status == 1) {
        if (!data || len == 0) {
            return 0;
        }
        if ((u32)g_map_notif_len + len > MAP_NOTIF_RAM_BUF_SIZE) {
            log_error("MAP notif overflow: %d+%d>%d",
                      g_map_notif_len, len, MAP_NOTIF_RAM_BUF_SIZE);
            g_map_notif_len = 0;
            return 0;
        }
        memcpy(g_map_notif_buf + g_map_notif_len, data, len);
        g_map_notif_len += len;
        log_info("MAP notif append: %d, total=%d", len, g_map_notif_len);
        return 0;
    }

    // status=0: 结束数据，拼上之前累积的数据
    // 注意: status=0 时 len 可能为 0（所有数据已在 status=1 分包中收完）
    if (!data && len > 0) {
        g_map_notif_len = 0;
        return 0;
    }

    // 合并最后一段到静态缓冲区
    u16 total = g_map_notif_len + len;
    if (total > MAP_NOTIF_RAM_BUF_SIZE) {
        log_error("MAP notif final overflow: %d+%d>%d",
                  g_map_notif_len, len, MAP_NOTIF_RAM_BUF_SIZE);
        g_map_notif_len = 0;
        return 0;
    }
    if (len > 0) {
        memcpy(g_map_notif_buf + g_map_notif_len, data, len);
    }

    // 确保XML数据以'\0'结尾，mxmlLoadString需要null-terminated字符串
    xml_buf = (char *)malloc(total + 1);
    if (!xml_buf) {
        g_map_notif_len = 0;
        return 0;
    }
    memcpy(xml_buf, g_map_notif_buf, total);
    xml_buf[total] = '\0';

    log_info("MAP notification XML(%d): %s\n", total, xml_buf);

    // 解析完成后重置累积长度
    g_map_notif_len = 0;

    // 解析XML
    tree = mxmlLoadString(NULL, NULL, xml_buf);
    if (!tree) {
        log_info("MAP: XML parse failed\n");
        free(xml_buf);
        return 0;
    }

    // 查找 <event .../> 节点
    event_node = mxmlFindElement(tree, tree, "event", NULL, NULL, MXML_DESCEND_ALL);
    if (event_node) {
        const char *val;

        // type: 事件类型 (NewMessage/MessageDeleted/MessageShift/...)
        val = mxmlElementGetAttr(event_node, "type");
        log_info("MAP event type    : %s\n", val ? val : "(null)");

        // handle: 消息句柄
        val = mxmlElementGetAttr(event_node, "handle");
        log_info("MAP event handle  : %s\n", val ? val : "(null)");
        if (val) {
            u16 handle_len = strlen(val) + 1;
            memcpy(msg_handle, val, handle_len);
            mxmlDelete(tree);
            free(xml_buf);
            return handle_len - 1;
        }

        // folder: 目标文件夹路径
        val = mxmlElementGetAttr(event_node, "folder");
        log_info("MAP event folder  : %s\n", val ? val : "(null)");

        // old_folder: 源文件夹路径
        val = mxmlElementGetAttr(event_node, "old_folder");
        if (val) {
            log_info("MAP event old_fldr: %s\n", val);
        }

        // msg_type: 消息类型 (SMS_GSM/SMS_CDMA/EMAIL/MMS/IM/...)
        val = mxmlElementGetAttr(event_node, "msg_type");
        if (val) {
            log_info("MAP event msg_type: %s\n", val);
        }

        // datetime: 时间戳
        val = mxmlElementGetAttr(event_node, "datetime");
        if (val) {
            log_info("MAP event datetime: %s\n", val);
        }

        // subject: 主题
        val = mxmlElementGetAttr(event_node, "subject");
        if (val) {
            log_info("MAP event subject : %s\n", val);
        }

        // sender_name: 发送者
        val = mxmlElementGetAttr(event_node, "sender_name");
        if (val) {
            log_info("MAP event sender  : %s\n", val);
        }

        // priority: 优先级
        val = mxmlElementGetAttr(event_node, "priority");
        if (val) {
            log_info("MAP event priority: %s\n", val);
        }
    } else {
        log_info("MAP: no <event> element found\n");
    }

    mxmlDelete(tree);
    free(xml_buf);
    return 0;
}

/* ***************************************************************************/
/**
 * @brief   ：map_message_packet_handle
 *
 * @参数    ：data       - bMessage数据(协议栈已剥离OBEX header)
 * @参数    ：len        - 数据长度
 * @参数    ：op_type    - 数据类型  4收件箱  5发件箱 6 发送中  8草稿箱  7删除箱
 * @参数    ：status     - 数据状态，0 结束数据   1不完整数据需要继续获取
 *
 * @返回参数： 0 自动回复获取下一包命令； 1 用户手动发送
 *
 * @解析    ：bMessage格式 (CRLF分隔)
 *            BEGIN:BMSG
 *            VERSION:1.0
 *            STATUS:UNREAD
 *            TYPE:SMS_GSM
 *            BEGIN:VCARD
 *            TEL:10659874
 *            END:VCARD
 *            BEGIN:BBODY
 *            BEGIN:MSG
 *            <短信正文>
 *            END:MSG
 *            END:BBODY
 *            END:BMSG
 *
 * @说明    ：status=1 时将数据累积到静态RAM缓冲区；
 *           status=0 时拼上最后一段，mxml解析XML格式消息列表
 */
/* ***************************************************************************/

#define MAP_MSG_RAM_BUF_SIZE    8192

#pragma bss_seg(".map_msg.bss")
static u8  g_map_msg_buf[MAP_MSG_RAM_BUF_SIZE];
static u16 g_map_msg_len;
#pragma bss_seg()

// XML转义字符解码（&lt; &gt; &amp; &quot; &apos;）
static void xml_unescape(char *s)
{
    char *r = s, *w = s;
    while (*r) {
        if (*r == '&') {
            if (strncmp(r, "&lt;", 4) == 0)   {
                *w++ = '<';
                r += 4;
                continue;
            }
            if (strncmp(r, "&gt;", 4) == 0)   {
                *w++ = '>';
                r += 4;
                continue;
            }
            if (strncmp(r, "&amp;", 5) == 0)  {
                *w++ = '&';
                r += 5;
                continue;
            }
            if (strncmp(r, "&quot;", 6) == 0) {
                *w++ = '"';
                r += 6;
                continue;
            }
            if (strncmp(r, "&apos;", 6) == 0) {
                *w++ = '\'';
                r += 6;
                continue;
            }
        }
        *w++ = *r++;
    }
    *w = '\0';
}

static void parse_msg_xml(u8 *data, u16 len, u8 op_type)
{
    mxml_node_t *tree, *node;
    const char  *val;
    char *xml_buf;

    if (!data || len == 0) {
        return;
    }

    // mxml需要null-terminated，分配len+1
    xml_buf = (char *)malloc(len + 1);
    if (!xml_buf) {
        return;
    }
    memcpy(xml_buf, data, len);
    xml_buf[len] = '\0';

    log_info("MAP XML parse(%d)", len);

    // DEBUG: dump first 256 and last 80 bytes to locate XML corruption
    {
        u16 dump_head = len > 256 ? 256 : len;
        u16 dump_tail = len > 80 ? 80 : len;
        u16 tail_off = len - dump_tail;

        log_info("MAP XML head[0..%d]:", dump_head - 1);
        log_info_hexdump(data, dump_head);
        log_info("MAP XML tail[%d..%d]:", tail_off, len - 1);
        log_info_hexdump(data + tail_off, dump_tail);
    }

    tree = mxmlLoadString(NULL, NULL, xml_buf);
    if (!tree) {
        // 常见失败原因：body末尾有垃圾字节(E4 1E等)
        // 尝试截断到 </MAP-msg-listing>\n 之后再重试
        char *end_tag = strstr(xml_buf, "</MAP-msg-listing>");
        if (end_tag) {
            char *cut = end_tag + strlen("</MAP-msg-listing>");
            if (*cut == '\n') {
                cut++;    // 保留末尾换行
            }
            *cut = '\0';
            log_info("MAP XML retry with truncated buf (%d -> %d)",
                     len, (int)(cut - xml_buf));
            tree = mxmlLoadString(NULL, NULL, xml_buf);
        }

        if (!tree) {
            log_info("MAP XML parse failed");
            free(xml_buf);
            return;
        }
    }

    // 遍历全部 <msg .../> 子节点
    int idx = 0;
    node = mxmlFindElement(tree, tree, "msg", NULL, NULL, MXML_DESCEND_ALL);
    while (node && idx < 50) {
        log_info("--- msg[%d] ---", idx);

        val = mxmlElementGetAttr(node, "handle");
        log_info("  handle           : %s", val ? val : "");

        val = mxmlElementGetAttr(node, "subject");
        if (val) {
            char *subj = malloc(strlen(val) + 1);
            if (subj) {
                strcpy(subj, val);
                xml_unescape(subj);
                log_info("  subject          : %s", subj);
                free(subj);
            }
        }

        val = mxmlElementGetAttr(node, "datetime");
        if (val) {
            log_info("  datetime         : %s", val);
        }

        val = mxmlElementGetAttr(node, "sender_name");
        if (val) {
            log_info("  sender_name      : %s", val);
        }

        val = mxmlElementGetAttr(node, "sender_addressing");
        if (val) {
            log_info("  sender_addressing: %s", val);
        }

        val = mxmlElementGetAttr(node, "recipient_name");
        if (val && val[0]) {
            log_info("  recipient_name   : %s", val);
        }

        val = mxmlElementGetAttr(node, "type");
        if (val) {
            log_info("  type             : %s", val);
        }

        val = mxmlElementGetAttr(node, "size");
        if (val) {
            log_info("  size             : %s", val);
        }

        val = mxmlElementGetAttr(node, "reception_status");
        if (val) {
            log_info("  reception_status : %s", val);
        }

        val = mxmlElementGetAttr(node, "text");
        if (val) {
            log_info("  text             : %s", val);
        }

        val = mxmlElementGetAttr(node, "read");
        if (val) {
            log_info("  read             : %s", val);
        }

        idx++;
        node = mxmlFindElement(node, tree, "msg", NULL, NULL, MXML_DESCEND_ALL);
    }

    if (!idx) {
        log_info("MAP XML: no messages");
    }

    log_info("MAP XML: %d messages", idx);
    mxmlDelete(tree);
    free(xml_buf);
}

/* ====================================================================
 * bMessage 解析回调: 由 map.c 的 map_parse_bmessage() 驱动
 * ==================================================================== */

static void bmsg_on_msg_cb(const bmsg_parsed_t *msg, void *user_data)
{
    int *p_idx = (int *)user_data;

    log_info("--- bMessage[%d] ---", *p_idx);
    log_info("  version     : %s", msg->version);
    log_info("  status      : %s", msg->status);
    log_info("  type        : %s", msg->type);
    log_info("  folder      : %s", msg->folder);
    log_info("  vcard_name  : %s", msg->vcard_name);
    log_info("  vcard_tel   : %s", msg->vcard_tel);
    log_info("  vcard_fn    : %s", msg->vcard_fn);
    log_info("  encoding    : %s", msg->encoding);
    log_info("  charset     : %s", msg->charset);
    log_info("  body_length : %d", msg->body_length);
    log_info("  body_total_len: %d", msg->body_total_len);

    (*p_idx)++;
}

static void bmsg_on_body_cb(const char *line, int line_len, void *user_data)
{
    log_info("  body(%d): %s", line_len, line);
}

static void parse_msg_bmessage(u8 *data, u16 len, u8 op_type)
{
    int idx = 0;

    log_info("MAP bMessage parse(%d) op=%d", len, op_type);

    int count = map_parse_bmessage(data, len, bmsg_on_msg_cb, bmsg_on_body_cb, &idx);

    log_info("MAP bMessage: %d messages", count);
}

u8 map_message_packet_handle(u8 *data, u16 len, u8 op_type, u8 status)
{
    if (!data || len == 0) {
        return 0;
    }

    if (status == 1) {
        // ============================================================
        // status=1: 不完整数据，累积到静态RAM缓冲区
        // 不做任何flash写操作，避免反复擦写
        // ============================================================
        if (g_map_msg_len + len > MAP_MSG_RAM_BUF_SIZE) {
            log_error("MAP msg overflow: %d+%d>%d",
                      g_map_msg_len, len, MAP_MSG_RAM_BUF_SIZE);
            g_map_msg_len = 0;  // 溢出重置
            return 0;
        }

        memcpy(g_map_msg_buf + g_map_msg_len, data, len);
        g_map_msg_len += len;
        log_info("MAP msg append: %d, total=%d", len, g_map_msg_len);

        return 0;
    }

    // ================================================================
    // status=0: 结束数据，拼上最后一段，一次性解析
    // ================================================================
    u16 total = g_map_msg_len + len;

    // 合并最后一段到静态缓冲区
    if (g_map_msg_len > 0) {
        // 有多包累积：拼上最后一段
        if (total > MAP_MSG_RAM_BUF_SIZE) {
            log_error("MAP msg final overflow: %d+%d>%d",
                      g_map_msg_len, len, MAP_MSG_RAM_BUF_SIZE);
            g_map_msg_len = 0;
            return 0;
        }
        memcpy(g_map_msg_buf + g_map_msg_len, data, len);
    } else {
        // 单包完整消息：直接拷贝
        if (len > MAP_MSG_RAM_BUF_SIZE) {
            log_error("MAP msg too large: %d>%d", len, MAP_MSG_RAM_BUF_SIZE);
            return 0;
        }
        memcpy(g_map_msg_buf, data, len);
    }

    log_info("MAP message complete(%d)", total);

    /* 自动识别格式:
     *   '<' → XML (GetMessagesListing / GetFolderListing)
     *   'B' → bMessage (GetMessage 返回的消息体)
     */
    if (g_map_msg_buf[0] == '<') {
        parse_msg_xml(g_map_msg_buf, total, op_type);
    } else if (memcmp(g_map_msg_buf, "BEGIN:BMSG", 10) == 0) {
        parse_msg_bmessage(g_map_msg_buf, total, op_type);
    } else {
        log_info("MAP unknown format, head: %02X %02X %02X %02X",
                 g_map_msg_buf[0], g_map_msg_buf[1],
                 g_map_msg_buf[2], g_map_msg_buf[3]);
        // 尝试作为 XML 解析一次
        parse_msg_xml(g_map_msg_buf, total, op_type);
    }

    // 重置
    g_map_msg_len = 0;
    return 0;
}
#endif

void map_send_connect_cmd()
{
    if (user_map_support_message) {
        user_send_cmd_prepare(USER_CTRL_MAP_SET_NOTIFICATION, 0, NULL);
    } else {
        user_send_cmd_prepare(USER_CTRL_MAP_READ_TIME, 0, NULL);
    }

}

//连接成功回调
void map_connected_callback(u8 *addr)   //用于既要map完整功能又要获取时间场景
{
    g_printf(">>>lty map_connected_callback\n");
    if (user_map_support_message) {
       // user_send_cmd_prepare(USER_CTRL_MAP_READ_TIME, 0, NULL);
    }
}


#define PROFILE_CMD_TRY_AGAIN_LATER         -1004
void bt_get_time_date()
{
    int error = user_send_cmd_prepare(USER_CTRL_HFP_GET_PHONE_DATE_TIME, 0, NULL);
    printf(">>>>>error = %d\n", error);
    if (error == PROFILE_CMD_TRY_AGAIN_LATER) {
        sys_timeout_add(NULL, bt_get_time_date, 100);
    }
}
void phone_date_and_time_feedback(u8 *data,  u16 len)
{
    printf("time:%s ", data);
}
void map_phone_date_and_time_feedback_v2(u8 op_type, u8 *data, u16 len)
{
    if (len) {
        printf("time:%s ", data);
    } else {
        printf(">>>map get fail\n");
        sys_timeout_add(NULL, bt_get_time_date, 100);
    }
}

#endif  // USER_SUPPORT_PROFILE_MAP
