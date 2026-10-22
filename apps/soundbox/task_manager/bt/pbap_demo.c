/*
 * PBAP 电话本访问 demo（PCE 角色）
 *
 * ★ 本文件已加入 Makefile 的 objs，内容受 USER_SUPPORT_PROFILE_PBAP 控制：
 *   该宏为 0 时编译为空文件，为 1 时 demo 生效。
 *   - BT 状态事件已在 bt.c 的 bt_connction_status_event_handler() 中接入；
 *   - vCard 逐条回调仍需按 pbap_demo_vcard_handler() 上方的“★ 挂接方式”
 *     接进 task_manager/bt/bt_event_fun.c 的 phonebook_packet_handler()。
 *
 * 演示三个协议能力：
 *   1. 只查询条目数        —— MaxListCount=0，PSE 返回 PhonebookSize 且不带 Body
 *   2. 分页读取            —— MaxListCount  ListStartOffset
 *   3. 按偏移续读          —— 上层记录已收条数，下次以该 offset 继续
 *                            （PBAP 无断点续传原语）
 *
 * 协议参考: PBAP_v1.2.3 §5.1.4.3 / §5.1.4.4 / §5.1.4.5 / §5.1.4.10 / §6.7
 *
 * 说明：本文件只做协议能力的演示，不含本地存储。
 *       若要落盘，在 pbap_demo_vcard_handler() 里自行处理即可。
 */

#include "app_config.h"
#include <string.h>

#include "btstack/avctp_user.h"
#include "btstack/btstack_task.h"
#include "app_main.h"
#include "event.h"

#define LOG_TAG             "[PBAP_DEMO]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"

#if USER_SUPPORT_PROFILE_PBAP
/*----------------------------------------------------------------------------*/
/* 协议接口定义                                                                */
/*----------------------------------------------------------------------------*/

/* 电话本类型，取值与协议栈 bredr/opp.h 的 PHONEBOOK_TYPE 一致 */
enum {
    PBAP_PB_PHONE     = 0,  /* 手机电话本 pb   */
    PBAP_PB_SIM       = 1,  /* SIM 卡电话本    */
    PBAP_PB_OCH       = 2,  /* 已拨电话 och    */
    PBAP_PB_ICH       = 3,  /* 已接来电 ich    */
    PBAP_PB_MCH       = 4,  /* 未接来电 mch    */
    PBAP_PB_CCH       = 5,  /* 合并通话记录 cch */
    PBAP_PB_SPD       = 6,  /* 快速拨号 spd    */
    PBAP_PB_FAV       = 7,  /* 收藏联系人 fav  */
};

/* vCard 回调 type 参数取值，与协议栈 vCard.c 中 phonebook_packet_handler() 注释一致 */
enum {
    PBAP_CALL_TYPE_PHONEBOOK = 0,     /* 通讯录（pb / sim） */
    PBAP_CALL_TYPE_DIALED    = 1,     /* 已拨 */
    PBAP_CALL_TYPE_INCOME    = 2,     /* 已接 */
    PBAP_CALL_TYPE_MISS      = 3,     /* 未接 */
    PBAP_CALL_TYPE_CLOSE     = 0xff,  /* 本次传输结束 */
};

/* DatabaseIdentifier 长度 (PBAP §6.2.1 Table 6.3, Tag 0x0D) */
#define PBAP_DB_ID_LEN      16

/* 全部电话本条目数查询结束，BT_STATUS_PBAP_PHONEBOOK_SIZE 事件的 value 取该值
 * （btstack/avctp_user.h 中已有同名宏，这里保留一份便于单独拷贝使用） */
#ifndef PBAP_PHONEBOOK_SIZE_ALL_DONE
#define PBAP_PHONEBOOK_SIZE_ALL_DONE    0xFFFFFFFF
#endif

/* 传输结束回调（type == PBAP_CALL_TYPE_CLOSE）的 name 字段取值，用于区分结束原因
 * （同 bredr/opp.h 的 PBAP_DONE_BY_xxx） */
#define PBAP_DONE_BY_DOWNLOAD       "close"      /* 整本下载结束 */
#define PBAP_DONE_BY_SIZE_QUERY     "size_done"  /* 条目数查询结束（含全部查询） */
#define PBAP_DONE_BY_PAGE           "page_done"  /* 分页读取单页结束 */
#define PBAP_DONE_BY_DISCONNECT     "disconn"    /* 链路断开导致的结束 */

/*
 * 协议栈不对外提供 条目数 / 未接数 / DatabaseIdentifier 的读取接口：
 * 这三个缓存随 opp_info 在断链时一起释放，断开后取不到。
 * 数量请在 BT_STATUS_PBAP_PHONEBOOK_SIZE 事件里取（value 带条目数和类型）。
 */
u32 pbap_demo_query_size(u8 phonebook_type);
u32 pbap_demo_query_size_reset(u8 phonebook_type);
u32 pbap_demo_query_all_size(void);
u8  pbap_demo_get_size_of_type(u8 phonebook_type, u16 *out);
u8  pbap_demo_get_new_missed_calls(u8 phonebook_type, u8 *out);
u32 pbap_demo_read_page(u8 phonebook_type, u16 start_offset, u16 max_count);
u32 pbap_demo_stop(void);
int pbap_demo_bt_event_handler(struct bt_event *bt);

/*----------------------------------------------------------------------------*/
/* 演示用上下文                                                                */
/*----------------------------------------------------------------------------*/

struct pbap_demo_ctx {
    u8  running;                                /* 是否正在演示 */
    u8  phonebook_type;                         /* 当前读取的电话本类型 */
    u16 total_size;                             /* PSE 报告的总条目数 */
    u16 next_offset;                            /* 下一页起始偏移 */
    u16 page_size;                              /* 每页条数 */
    u16 received_in_page;                       /* 本页已收到条数 */
    u16 received_total;                         /* 累计收到条数 */
    u8  db_id[PBAP_DB_ID_LEN];                  /* 本次会话的 DatabaseIdentifier */
    u8  db_id_valid;                            /* db_id 是否有效 */
    u8  query_all_running;                      /* 正在执行“查询全部” */
    u8  size_of_type_valid[PBAP_PB_FAV  + 1];    /* size_of_type 是否有效 */
    u16 size_of_type[PBAP_PB_FAV  + 1];          /* 各类电话本条目数 */
    u8  new_missed_valid[PBAP_PB_FAV  + 1];      /* new_missed 是否有效 */
    u8  new_missed[PBAP_PB_FAV  + 1];            /* 各类未消除的未接来电数 */
};

static struct pbap_demo_ctx pbap_demo = {
    .page_size = 50,
};

/*----------------------------------------------------------------------------*/
/* vCard 回调 —— 每解析出一条联系人/通话记录都会进来                             */
/*----------------------------------------------------------------------------*/
/*
协议栈侧 vCard.c 的 phonebook_packet_handler 是 weak 空实现，
但 app 层 bt_event_fun.c 已提供了同名强符号（做 log 输出），因此本 demo
不占用该符号，改用 pbap_demo_vcard_handler()。

★ 挂接方式：
  在 apps/$(APP_CASE)/task_manager/bt/bt_event_fun.c 的
  phonebook_packet_handler() 里加：

      extern void pbap_demo_vcard_handler(u8 type, const u8 *name,
                                          const u8 *number, const char *date);
      pbap_demo_vcard_handler(type, name, number, (const char *)date);

@param type    PBAP_CALL_TYPE_xxx；0xff 表示本次传输结束
@param name    姓名（可能为 NULL）
@param number  号码（可能为 NULL）
@param date    通话时间（可能为 NULL，仅通话记录有）
*/
void pbap_demo_vcard_handler(u8 type, const u8 *name, const u8 *number, const char *date)
{
    /* 结束通知优先处理：此时可能已因本页读完而 running=0，不能被下面的门控滤掉；
     * type==0xff 时 name 是结束原因字符串（PBAP_DONE_BY_xxx），不是姓名 */
    if (type == PBAP_CALL_TYPE_CLOSE) {
        log_info("pbap transfer closed: %s, total %d\n",
                 name ? (const char *)name : "(null)", pbap_demo.received_total);
        return;
    }

    /* 非本 demo 发起的 PBAP 传输（如上层直接下发 USER_CTRL_PBAP_READ_PAGE）
     * 也会走到这里，若不过滤会污染本页条数统计，导致分页偏移算错 */
    if (!pbap_demo.running) {
        return;
    }

    pbap_demo.received_in_page;
    pbap_demo.received_total;

    log_info("pbap[%d] type=%d name=%s number=%s date=%s\n",
             pbap_demo.received_total, type,
             name ? (const char *)name : "(null)",
             number ? (const char *)number : "(null)",
             date ? date : "(null)");

    /* ---- 落盘位置 ----
     * 若需保存到本地，在此处调用自己的存储接口，例如：
     *   my_phonebook_save(type, name, number, date);
     * 注意 type==0 表示通讯录，type==1/2/3 表示通话记录，两者通常要分开存储。
     */
}

/*----------------------------------------------------------------------------*/
/* BT 状态事件 —— 接收协议栈上报的查询结果与分页结束通知                          */
/*----------------------------------------------------------------------------*/
int pbap_demo_bt_event_handler(struct bt_event *bt)
{
    u8  type;
    u16 size;
    int handled = 0;

    switch (bt->event) {
    case BT_STATUS_PBAP_PHONEBOOK_SIZE:
        handled = 1;
        /* 全部查询结束标志 */
        if (bt->value == PBAP_PHONEBOOK_SIZE_ALL_DONE) {
            log_info("pbap query all size finished\n");
            pbap_demo.query_all_running = 0;
            break;
        }
        /* value = (条目数 << 8) | 电话本类型 */
        type = bt->value & 0xff;
        size = bt->value >> 8;
        if (type > PBAP_PB_FAV) {
            /* 类型越界：size_of_type[] 只到 PBAP_PB_FAV，丢弃该事件避免写出界 */
            log_info("pbap phonebook size: invalid type %d, drop\n", type);
            break;
        }
        pbap_demo.size_of_type[type] = size;
        pbap_demo.size_of_type_valid[type] = 1;
        log_info("pbap phonebook size: type=%d size=%d\n", type, size);

        if (pbap_demo.query_all_running) {
            /* 全部查询模式：由协议栈自己推进下一类，这里只收结果 */
            break;
        }
        /* 单类型查询模式：拿到总量后，开始分页读取 */
        pbap_demo.total_size = size;
        pbap_demo_read_page(pbap_demo.phonebook_type, 0, pbap_demo.page_size);
        break;

    case BT_STATUS_PBAP_NEW_MISSED_CALLS:
        handled = 1;
        /* value = (未消除未接数 << 8) | 电话本类型；仅 mch/cch 会返回 */
        type = bt->value & 0xff;
        if (type > PBAP_PB_FAV) {
            log_info("pbap new missed calls: invalid type %d, drop\n", type);
            break;
        }
        pbap_demo.new_missed[type] = bt->value >> 8;
        pbap_demo.new_missed_valid[type] = 1;
        log_info("pbap new missed calls: type=%d count=%d\n",
                 type, pbap_demo.new_missed[type]);
        break;

    case BT_STATUS_PBAP_PAGE_DONE:
        handled = 1;
        /* 已 stop() 或本页不属于当前会话：不得再推进分页，否则已被
         * 用户停止的传输会被本事件重新拉起 */
        if (!pbap_demo.running) {
            log_info("pbap page done but not running, ignore\n");
            break;
        }
        /* value = 本页起始偏移 */
        log_info("pbap page done: offset=%d, got %d in this page, %d total\n",
                 (u16)bt->value, pbap_demo.received_in_page, pbap_demo.received_total);

        pbap_demo.next_offset = (u16)bt->value + pbap_demo.received_in_page;

        /* 终止条件：本页条数不足一页，或已达总量 (PBAP §4.2 条目按索引升序交付) */
        if (pbap_demo.received_in_page < pbap_demo.page_size
            || (pbap_demo.total_size && pbap_demo.next_offset >= pbap_demo.total_size)) {
            log_info("pbap read finished, total %d\n", pbap_demo.received_total);
            pbap_demo.running = 0;
            break;
        }

        /* 续读下一页：ListStartOffset = 已收条数 (PBAP §5.1.4.4) */
        pbap_demo.received_in_page = 0;
        pbap_demo_read_page(pbap_demo.phonebook_type, pbap_demo.next_offset, pbap_demo.page_size);
        break;

    default:
        break;
    }
    return handled;
}

/*----------------------------------------------------------------------------*/
/* 对外接口                                                                    */
/*----------------------------------------------------------------------------*/

u32 pbap_demo_query_size(u8 phonebook_type)
{
    u8 param = phonebook_type;

    log_info("pbap query size, type=%d\n", phonebook_type);
    pbap_demo.phonebook_type = phonebook_type;
    pbap_demo.total_size = 0;
    pbap_demo.received_total = 0;
    pbap_demo.received_in_page = 0;
    pbap_demo.query_all_running = 0;

    /* param: u8 phonebook_type */
    return user_send_cmd_prepare(USER_CTRL_PBAP_QUERY_SIZE, 1, &param);
}

/*
查询条目数并清零手机侧未接来电计数（仅 mch/cch 有效）

param: u8[2] = {phonebook_type, reset_flag(1=清零)}
PSE 会把清零前的未接数放在 NewMissedCalls 中返回。
*/
u32 pbap_demo_query_size_reset(u8 phonebook_type)
{
    u8 param[2] = { phonebook_type, 1 };

    log_info("pbap query size and reset missed calls, type=%d\n", phonebook_type);
    pbap_demo.phonebook_type = phonebook_type;
    pbap_demo.total_size = 0;
    pbap_demo.received_total = 0;
    pbap_demo.received_in_page = 0;
    pbap_demo.query_all_running = 0;

    return user_send_cmd_prepare(USER_CTRL_PBAP_QUERY_SIZE, 2, param);
}

u32 pbap_demo_query_all_size(void)
{
    log_info("pbap query all size\n");
    memset(pbap_demo.size_of_type, 0, sizeof(pbap_demo.size_of_type));
    memset(pbap_demo.size_of_type_valid, 0, sizeof(pbap_demo.size_of_type_valid));
    memset(pbap_demo.new_missed, 0, sizeof(pbap_demo.new_missed));
    memset(pbap_demo.new_missed_valid, 0, sizeof(pbap_demo.new_missed_valid));
    pbap_demo.query_all_running = 1;
    pbap_demo.received_total = 0;
    pbap_demo.received_in_page = 0;

    /* 无 param */
    return user_send_cmd_prepare(USER_CTRL_PBAP_QUERY_ALL_SIZE, 0, NULL);
}

/*
取某类电话本的条目数

@param phonebook_type  PBAP_PB_xxx
@param out            输出条目数
@return 1 有效，0 该类未查询或查询失败
*/
u8 pbap_demo_get_size_of_type(u8 phonebook_type, u16 *out)
{
    if (out == NULL
        || phonebook_type > PBAP_PB_FAV
        || !pbap_demo.size_of_type_valid[phonebook_type]) {
        return 0;
    }
    *out = pbap_demo.size_of_type[phonebook_type];
    return 1;
}

/*
取某类电话本的未消除未接来电数（仅 mch/cch 有效）

@param phonebook_type  PBAP_PB_xxx
@param out            输出未接来电数
@return 1 有效，0 该类未查询或 PSE 未返回
*/
u8 pbap_demo_get_new_missed_calls(u8 phonebook_type, u8 *out)
{
    if (out == NULL
        || phonebook_type > PBAP_PB_FAV
        || !pbap_demo.new_missed_valid[phonebook_type]) {
        return 0;
    }
    *out = pbap_demo.new_missed[phonebook_type];
    return 1;
}

u32 pbap_demo_read_page(u8 phonebook_type, u16 start_offset, u16 max_count)
{
    /* param: u8[5] = {type, offset_l, offset_h, count_l, count_h} */
    u8 param[5];

    param[0] = phonebook_type;
    param[1] = start_offset & 0xff;
    param[2] = (start_offset >> 8) & 0xff;
    param[3] = max_count & 0xff;
    param[4] = (max_count >> 8) & 0xff;

    log_info("pbap read page: type=%d offset=%d count=%d\n",
             phonebook_type, start_offset, max_count);

    if (pbap_demo.running == 0) {
        pbap_demo.received_total = 0;
    }
    pbap_demo.running = 1;
    pbap_demo.received_in_page = 0;

    return user_send_cmd_prepare(USER_CTRL_PBAP_READ_PAGE, 5, param);
}

u32 pbap_demo_stop(void)
{
    pbap_demo.running = 0;
    return user_send_cmd_prepare(USER_CTRL_PBAP_STOP_READING, 0, NULL);
}

/*----------------------------------------------------------------------------*/
/* 跨会话续读说明                                                              */
/*----------------------------------------------------------------------------*/
/*
协议要点 (PBAP_v1.2.3 §5.1.4.10):
  - PBAP 没有断点续传原语，OBEX Connection ID 与通道绑定，断链即失效
  - 续读靠应用层持久化 {电话本类型, 已收条数}
  - DatabaseIdentifier 可作一致性判据，但协议栈不对外提供读取接口：
    它随 opp_info 在断链时释放，断开后取不到（见 bredr/opp.h 的说明）。
    若确需该判据，应在 PBAP_DONE_BY_* 结束回调中通过 phonebook_packet_handler
    的扩展字段取走并落盘，或在协议栈侧补一个 weak 上报接口。
  - 因此本 demo 只做 offset 续读：上层自行记录已收条数，下次从该 offset 继续。

用法:
  1. 分页读取过程中记录进度（pbap_demo.received_total）
  2. 断点续读:
         pbap_demo_read_page(PBAP_PB_PHONE, 已收条数, 50);
*/
#endif /* #if USER_SUPPORT_PROFILE_PBAP */