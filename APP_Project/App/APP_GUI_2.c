#include "APP_GUI_2.h"
#include "APP_GUI_1.h"           /* Current_Time / UI_Time_t */
#include <stdio.h>
#include <stdbool.h>

//*********************************以下均为FREERTOS操作*****************************************
//创建一个RBGLED_SET的发送队列
QueueHandle_t RGBLED_SET_Queue;


//创建一个是事件组的蓝牙开关的事件组
EventGroupHandle_t BlueTooth_Switch_Event_Group;



//创建一个是事件组的wifi开关的事件组
EventGroupHandle_t Wifi_Switch_Event_Group;

//创建一个发送wifi数据的队列
QueueHandle_t Wifi_Data_Queue;
//同步是时间队列
QueueHandle_t Sync_Time_Queue;

//等待心跳检测开启的任务
// QueueHandle_t HeartBeat_Semaphore;
//创建一个发送心跳检测数据的队列
QueueHandle_t HeartBeat_Data_Queue;

//******************************************************************************************** 

//闹钟设置
static lv_obj_t *hour_roller, *min_roller;

//心率的数据
static uint16_t heart_value  = 0;


/* 消息提示框定时消失回调 */
static void inf_del_timer_cb(lv_timer_t * timer)
{
     lv_obj_t * inf_obj = (lv_obj_t *)timer->user_data;   // v8.2 直接访问结构体成员
    lv_obj_del(inf_obj);                                 // v8.2 使用 lv_obj_del
    lv_timer_del(timer); 
}

/* 弹出消息提示框, 500ms 后自动消失 (供事件回调调用) */
void UI_INF_DIS(const char * msg)
{
    /* 底部居中容器 */
    lv_obj_t * inf_obj = lv_obj_create(lv_scr_act());
    lv_obj_set_size(inf_obj, 100, 30);
    lv_obj_align(inf_obj, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_set_style_bg_color(inf_obj, lv_color_hex(0x1a1a2e), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(inf_obj, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(inf_obj, 6, LV_PART_MAIN);

    /* 文本 */
    lv_obj_t * inf_label = lv_label_create(inf_obj);
    lv_label_set_text(inf_label, msg);
    //设置颜色
    lv_obj_set_style_text_color(inf_label, lv_color_hex(0xffffff), LV_PART_MAIN);
    lv_obj_set_style_text_font(inf_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_center(inf_label);

    /* 500ms 后自动删除 (one-shot) */
    lv_timer_t * timer = lv_timer_create(inf_del_timer_cb, 500, inf_obj);
    lv_timer_set_repeat_count(timer, 1);
}


static int hour_selected = 0;
static int min_selected = 0;
void Alarm_switch_event_cb(lv_event_t * e)
{
    lv_obj_t * sw = lv_event_get_target(e);
    //判断sw的开关状态
    if(lv_obj_has_state(sw, LV_STATE_CHECKED))
    {
        //消息框弹出消息
        UI_INF_DIS("OPEN");
        //开启RTC闹钟
        sAlarm.Alarm = RTC_ALARM_A; // 选择闹钟A
        // 设置闹钟时间，例如10秒后
        sAlarm.AlarmTime.Hours = hour_selected;
        sAlarm.AlarmTime.Minutes = min_selected;
        sAlarm.AlarmTime.Seconds = 0;
        sAlarm.AlarmMask = RTC_ALARMMASK_DATEWEEKDAY ; // 精确匹配所有时间字段
        HAL_RTC_SetAlarm_IT(&hrtc, &sAlarm, RTC_FORMAT_BIN);
    }
    else
    {
         UI_INF_DIS("CLOSE");
         //关闭闹钟
         HAL_RTC_DeactivateAlarm(&hrtc, RTC_ALARM_A);
    }
}


void Alarm_Btn_event_cb(lv_event_t * e)
{
    lv_obj_t * btn = lv_event_get_target(e);
   UI_INF_DIS("SET");

    //记录滚轮设置的值
    hour_selected =  lv_roller_get_selected(hour_roller);
    min_selected =  lv_roller_get_selected(min_roller);
}


///---------------------------------------------------------

/* ── 持久状态 ── */
static bool       wifi_on = false;
static bool       ble_on  = false;
static lv_obj_t * clock_dropdowns[5];  /* dropdown 指针持久化 */

RGB_LED_SET_t RGB_LED_SET = {
    .b_val = 0,
    .g_val = 0,
    .r_val = 0,
};



uint8_t wifi_status = 0;
/* Switch 回调: 状态变化时保存 */
static void wifi_switch_cb(lv_event_t * e)
{
    lv_obj_t * sw = lv_event_get_target(e);
    wifi_on = lv_obj_has_state(sw, LV_STATE_CHECKED);

    if (wifi_on) {
        //写2位
        xEventGroupSetBits(Wifi_Switch_Event_Group, BIT_2);

        UI_INF_DIS("LOAD...");
			
				wifi_status = 1;

    } else {
        //写3位
        xEventGroupSetBits(Wifi_Switch_Event_Group, BIT_3);

        UI_INF_DIS("CLOSE...");
			
				wifi_status = 0;
    }

}


static void ble_switch_cb(lv_event_t * e)
{
    lv_obj_t * sw = lv_event_get_target(e);
    ble_on = lv_obj_has_state(sw, LV_STATE_CHECKED);

    if (ble_on) {
        //写0位
        xEventGroupSetBits(BlueTooth_Switch_Event_Group, BIT_0);
        xEventGroupClearBits(BlueTooth_Switch_Event_Group, BIT_1);
    } else {
        //写1位
        xEventGroupSetBits(BlueTooth_Switch_Event_Group, BIT_1);
        xEventGroupClearBits(BlueTooth_Switch_Event_Group, BIT_0);
    }

}

/* Slider 回调: R / G / B 各自保存 */
static void slider_r_cb(lv_event_t * e)
{
    lv_obj_t * slider = lv_event_get_target(e);
    RGB_LED_SET.r_val = lv_slider_get_value(slider);
    lv_label_set_text_fmt(lv_obj_get_user_data(slider), "%d", RGB_LED_SET.r_val);
    //发送RGBLED_SET数据
    xQueueSend(RGBLED_SET_Queue, &RGB_LED_SET, 0);
}
static void slider_g_cb(lv_event_t * e)
{
    lv_obj_t * slider = lv_event_get_target(e);
    RGB_LED_SET.g_val = lv_slider_get_value(slider);
    lv_label_set_text_fmt(lv_obj_get_user_data(slider), "%d", RGB_LED_SET.g_val);
    //发送RGBLED_SET数据
    xQueueSend(RGBLED_SET_Queue, &RGB_LED_SET, 0);
}
static void slider_b_cb(lv_event_t * e)
{
    lv_obj_t * slider = lv_event_get_target(e);
    RGB_LED_SET.b_val = lv_slider_get_value(slider);
    lv_label_set_text_fmt(lv_obj_get_user_data(slider), "%d", RGB_LED_SET.b_val);
    //发送RGBLED_SET数据
    xQueueSend(RGBLED_SET_Queue, &RGB_LED_SET, 0);
}

/* ────────────────────────────
 *  导航状态
 * ──────────────────────────── */
typedef enum {
    PAGE_LIST,
    PAGE_WIFI,
    PAGE_BLE,
    PAGE_LIGHT,
    PAGE_HEARTBEAT,
    PAGE_CLOCK,
    PAGE_ALARM,
} page_t;

static page_t current_page = PAGE_LIST;


//--------------------------心跳刷新-------------------------


/* 心跳页的静态指针，供刷新定时器访问 */
static lv_obj_t *heart_arc;
static lv_obj_t *heart_value_label;

/* 心跳值周期刷新（跑在 LVGL 线程里，线程安全） */
static void function_refresh_cb(lv_timer_t *timer)
{
    if (current_page == PAGE_HEARTBEAT) 
    {
    // 不在心跳页就跳过
        /* 非阻塞读队列，拿到最新心率就更新 */
        if (xQueueReceive(HeartBeat_Data_Queue, &heart_value, 0) == pdPASS) {
            lv_arc_set_value(heart_arc, heart_value);
            lv_label_set_text_fmt(heart_value_label, "Heart: %d", heart_value);
        }
    }
    else return;
}

//---------------------------------------------------------------

/* ────────────────────────────
 *  前向声明
 * ──────────────────────────── */
static void nav_to(page_t page);
static void btn_callback(lv_event_t * e);

/* 延迟跳转: 避免在事件回调中直接 nav_to (会删除按钮自身导致崩溃) */
static void deferred_nav_cb(lv_timer_t * t)
{
    lv_timer_del(t);
    nav_to(PAGE_LIST);
}

/* Confirm 回调: 从滚轮读取并更新 Current_Time, 延迟返回列表 */
static void btn_ok_event_cb(lv_event_t * e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;

    uint16_t index;
    index = lv_dropdown_get_selected(clock_dropdowns[0]);
    // Current_Time.year = index + 2020;
    RTC_Date.Year = index + 20; //最小年份是2020 0索引是2020年
    index = lv_dropdown_get_selected(clock_dropdowns[1]);
    // Current_Time.month = index + 1;
    RTC_Date.Month = index + 1;
    index = lv_dropdown_get_selected(clock_dropdowns[2]);
    // Current_Time.day = index + 1;
    RTC_Date.Date = index + 1;
    index = lv_dropdown_get_selected(clock_dropdowns[3]);
    // Current_Time.hour = index;
    RTC_Time.Hours = index;
    index = lv_dropdown_get_selected(clock_dropdowns[4]);
    // Current_Time.minute = index;
    RTC_Time.Minutes = index;

    //设置最新的RTC时间
    HAL_RTC_SetDate(&hrtc,&RTC_Date,RTC_FORMAT_BIN);
    HAL_RTC_SetTime(&hrtc,&RTC_Time,RTC_FORMAT_BIN);

    /* 回退到 list 页面 (延迟跳转, 避免删除按钮自身) */
    lv_timer_create(deferred_nav_cb, 1, NULL);
}

static void btn_ok1_event_cb(lv_event_t * e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    uint8_t mutex = 0x10;
    xQueueSend(Sync_Time_Queue, &mutex, 0);
    /* 回退到 list 页面 (延迟跳转, 避免删除按钮自身) */
    lv_timer_create(deferred_nav_cb, 1, NULL);
}

/* ────────────────────────────
 *  通用返回按钮
 * ──────────────────────────── */
static lv_obj_t * add_back_btn(lv_obj_t * parent)
{
    lv_obj_t * btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 60, 30);
    lv_obj_align(btn, LV_ALIGN_TOP_LEFT, 5, 5);

    lv_obj_t * label = lv_label_create(btn);
    lv_label_set_text(label, LV_SYMBOL_LEFT " Back");
    lv_obj_center(label);

    lv_obj_add_event_cb(btn, btn_callback, LV_EVENT_CLICKED,
                        (void *)(uintptr_t)PAGE_LIST);
    return btn;
}

/*____________________________
 * OTA 窗口选择创建（优化版）
 *____________________________*/



/* ---------- 常量 ---------- */
#define OTA_CHECK_TIMEOUT_MS   4000   /* 等待升级包结果超时 */
#define OTA_CHECK_POLL_MS      1000    /* 队列轮询周期 */

typedef enum {
    OTA_PKG_OK        = 0xA0,  /* 获取升级包成功 */
    OTA_PKG_FAIL      = 0xA1,  /* 获取升级包失败 */
    OTA_PKG_NOT_EXIST = 0xA2,  /* 升级包不存在 */
} ota_pkg_result_t;

/* ---------- 模块内状态 ---------- */
typedef struct {
    lv_obj_t   *checking_box;  /* "OTA CHECKing..." 弹窗 */
    lv_timer_t *poll_timer;    /* 队列轮询定时器 */
    uint32_t    start_tick;    /* 开始等待的时间戳 */
    bool        busy;          /* 防重入 */
} ota_ui_ctx_t;

static ota_ui_ctx_t s_ota_ui;

/* ==========================================================
 *  工具
 * ========================================================== */
static lv_obj_t *ota_notice_create(const char *text, bool closable)
{
    lv_obj_t *mb = lv_msgbox_create(NULL, "Notice", text, NULL, closable);
    lv_obj_center(mb);
    return mb;
}

/* 注意：这是从 msgbox 事件的冒泡回调里拿 msgbox 的正确方式 */
static inline lv_obj_t *ota_event_msgbox(lv_event_t *e)
{
    return lv_event_get_current_target(e);   /* 不是 lv_event_get_target */
}

/* ==========================================================
 *  结果弹窗："OK" → 重启进 Boot 升级
 * ========================================================== */
static void ota_result_ok_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED)
        return;

    lv_obj_t *mb  = ota_event_msgbox(e);
    uint16_t  idx = lv_msgbox_get_active_btn(mb);

    lv_msgbox_close(mb);

    if (idx == 0) {                          /* OK */
        DEBUG_Print("OK 按钮按下，重启进入 Boot 升级");
        iap_reset_to_boot();
    }
    /* 其它情况：用户点了右上角 X 关闭，什么也不做 */
}

/* ==========================================================
 *  根据后台任务返回的结果弹窗
 * ========================================================== */

/**
 * @brief 消息框关闭按钮的事件回调函数
 * @param e LVGL事件对象
 */
static void msgbox_close_btn_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED)
        return;

    // 从事件中获取触发事件的消息框对象
    lv_obj_t *msgbox = lv_event_get_current_target(e);
    if (msgbox) {
        // 使用正确的API关闭消息框和遮罩层
        lv_msgbox_close(msgbox);
    }
}

static lv_obj_t *ota_notice1_create(const char *text, bool closable)
{
    lv_obj_t *mb = lv_msgbox_create(NULL, "Notice", text, NULL, closable);
    lv_obj_center(mb);

    if (closable) {
        lv_obj_t *close_btn = lv_msgbox_get_close_btn(mb); 
        if (close_btn) {
            //绑定我们自己的包装函数，而不是直接强转 lv_msgbox_close
            lv_obj_add_event_cb(close_btn, msgbox_close_btn_cb, LV_EVENT_CLICKED, NULL);
        }
    }
    return mb;
}


static void ota_show_result(uint8_t val)
{
    switch (val) {
    case OTA_PKG_OK: {
        static const char *btns[] = {"OK", NULL};
        lv_obj_t *mb = lv_msgbox_create(NULL, "Notice",
                                        "Do you want to update?",
                                        btns, true);
        lv_obj_center(mb);
        lv_obj_add_event_cb(mb, ota_result_ok_cb, LV_EVENT_CLICKED, NULL);
        break;
    }
    case OTA_PKG_FAIL:
			ota_notice1_create("GET PACKAGE FAIL",true);
//        ota_notice_create("GET PACKAGE FAIL", true);
        break;
    case OTA_PKG_NOT_EXIST:
        ota_notice1_create("NO PACKAGE", true);
        break;
    default:
        ota_notice1_create("UNKNOWN OTA RESULT", true);
        break;
    }
}

/* ==========================================================
 *  非阻塞轮询：查队列 / 超时（运行在 UI 上下文，绝不阻塞）
 * ========================================================== */
static void ota_check_poll_cb(lv_timer_t *t)
{
    uint8_t val = 0;
    bool    done = false;
    bool    timeout = false;

    /* ⬇️ 加 NULL 防御：队列没建立时直接判超时，绝不进 xQueueReceive */
    if (OTA_check_Queue != NULL &&
        xQueueReceive(OTA_check_Queue, &val, 0) == pdPASS)
    {
        done = true;
    }
    else if (lv_tick_elaps(s_ota_ui.start_tick) >= OTA_CHECK_TIMEOUT_MS)
    {
        done = timeout = true;
    }

    if (!done) return;

    lv_timer_del(t);
    s_ota_ui.poll_timer = NULL;
    if (s_ota_ui.checking_box) {
        lv_msgbox_close(s_ota_ui.checking_box);
        s_ota_ui.checking_box = NULL;
    }
    s_ota_ui.busy = false;

    if (timeout)
        ota_notice_create("OTA CHECK TIMEOUT", true);
    else
        ota_show_result(val);
}

/* ==========================================================
 *  开始 OTA 检查（由 lv_async_call 在 UI 线程执行，不阻塞）
 * ========================================================== */
static void ota_check_start_async(void *arg)
{
    (void)arg;

    if (s_ota_ui.busy)                       /* 防重入 */
        return;
    s_ota_ui.busy = true;

		DEBUG_Print("Test3");
		
    /* checking 弹窗不给关闭按钮，避免用户关掉后状态僵死 */
    s_ota_ui.checking_box = ota_notice_create("OTA CHECKing...", false);
    s_ota_ui.start_tick   = lv_tick_get();
    s_ota_ui.poll_timer   = lv_timer_create(ota_check_poll_cb,
                                            OTA_CHECK_POLL_MS, NULL);
}
/* ==========================================================
 *  询问窗口：OK / Close
 * ========================================================== */
static void ota_ask_btn_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED)
        return;

		lv_obj_t *mb  = ota_event_msgbox(e);
    uint16_t  idx = lv_msgbox_get_active_btn(mb);
    
		lv_msgbox_close(mb);
    if (idx == 0) {       
				DEBUG_Print("Test2");			/* OK */
			//使用事件组(借用一下wifi开关)
			xEventGroupSetBits(Wifi_Switch_Event_Group, 1 << 6);
        lv_async_call(ota_check_start_async, NULL);  /* 显示 checking */
    }
}

/* ==========================================================
 *  OTA 入口
 * ========================================================== */
static void OTA_WIN_callback(void *args)
{
    (void)args;

    static const char *btns[] = {"OK", NULL};
    lv_obj_t *mb = lv_msgbox_create(NULL, "Notice",
                                    "Do you want to OTA_CHECK?",
                                    btns, true);
    lv_obj_center(mb);
    lv_obj_add_event_cb(mb, ota_ask_btn_cb, LV_EVENT_VALUE_CHANGED, NULL);
}
/*___________________________
WIFI未连接窗口
_____________________________*/

static void WIFI_NOTICE_callback(void *args)
{
    lv_obj_t *msgbox = lv_msgbox_create(NULL, "Notice", "WIFI isn't connect!", NULL, true);
    lv_obj_center(msgbox);
}

/* ────────────────────────────
 *  wifi按钮回调
 * ──────────────────────────── */
static void Wifi_btn_callback(lv_event_t * e)
{
    int data = (int)(uintptr_t)lv_event_get_user_data(e);  // 直接取整数值，不再解引用

    if(wifi_status)
		{
			if (data == 2)  // OTA 服务
			{
					DEBUG_Print("BUTTN %d", data);
					lv_async_call(OTA_WIN_callback, NULL);
			}
			else if (data == 1)
			{
					DEBUG_Print("BUTTN %d", data);
					uint8_t mutex = 0x18;
					xQueueSend(Wifi_Data_Queue, &mutex, 0);
			}
			else if(data == 3) //获取天气服务
			{
					DEBUG_Print("BUTTN %d", data);
					uint8_t mutex = 0x19;
					xQueueSend(Wifi_Data_Queue, &mutex, 0);
			}
		}
		else
		{
			lv_async_call(WIFI_NOTICE_callback, NULL);
		}
}


/* ────────────────────────────
 *  列表按钮回调 — 跳转子页面
 * ──────────────────────────── */
//判断时哪个页面被点击返回
enum BTN_TYPE {
    WIFI_BTN,
    BLE_BTN,
    LIGHT_BTN,
    HEARTBEAT_BTN,
    CLOCK_BTN,
    ALARM_BTN,
}BTN_categories;
static void btn_callback(lv_event_t * e)
{
    page_t target = (page_t)(uintptr_t)lv_event_get_user_data(e);
    // DEBUG_Print("List btn clicked, target=%d", target);

    if(BTN_categories == HEARTBEAT_BTN)
    {
        //关闭心跳检测任务
        vTaskSuspend(App_Task_HeartBeat_Handle);
    }
    else if(BTN_categories == LIGHT_BTN)
    {
        vTaskSuspend(App_Task_RGB_LED_Handle);
    }

    nav_to(target);
}

/* 返回主页回调 */
static void back_to_main_cb(lv_event_t * e)
{
    (void)e;
    IOT_UI_BackToMain();
}

/* ────────────────────────────
 *  导航 — 清屏并加载目标页
 * ──────────────────────────── */
static void nav_to(page_t page)
{
    lv_obj_clean(lv_scr_act());
    current_page = page;

    switch (page) {

    case PAGE_LIST: {
        /* 重新创建设置列表 */
        lv_obj_t * cont = lv_obj_create(lv_scr_act());
        lv_obj_set_size(cont, 240, 320);
        lv_obj_align(cont, LV_ALIGN_CENTER, 0, 0);

        /* 去除默认样式, 让列表填满容器不偏移 */
        lv_obj_clear_flag(cont, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_pad_all(cont, 0, LV_PART_MAIN);
        lv_obj_set_style_border_width(cont, 0, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(cont, LV_OPA_TRANSP, LV_PART_MAIN);
        lv_obj_set_style_radius(cont, 0, LV_PART_MAIN);
        lv_obj_set_style_shadow_width(cont, 0, LV_PART_MAIN);

        lv_obj_t * list = lv_list_create(cont);
        lv_obj_set_size(list, 240, 320);

        lv_list_add_text(list, "Settings");

        static const struct {
            const void * icon;
            const char * txt;
            page_t      target;
        } items[] = {
            { LV_SYMBOL_WIFI,       "WIFI",         PAGE_WIFI      },
            { LV_SYMBOL_BLUETOOTH,  "Bluetooth",    PAGE_BLE       },
            { LV_SYMBOL_CHARGE,     "Light",        PAGE_LIGHT     },
            { LV_SYMBOL_LOOP,        "Heartbeat",    PAGE_HEARTBEAT },
            { LV_SYMBOL_EDIT,        "Set Time",     PAGE_CLOCK     },
            { LV_SYMBOL_BELL,       "Alarm Clock",  PAGE_ALARM     },
        };

        for (int i = 0; i < 6; i++) {
            lv_obj_t * btn = lv_list_add_btn(list, items[i].icon,
                                                items[i].txt);
            lv_obj_add_event_cb(btn, btn_callback, LV_EVENT_CLICKED,
                                (void *)(uintptr_t)items[i].target);
        }

        /* 返回主页按钮 */
        {
            lv_obj_t * back_btn = lv_list_add_btn(list, LV_SYMBOL_HOME,
                                                   "Return to Main");
            lv_obj_add_event_cb(back_btn, back_to_main_cb,
                                LV_EVENT_CLICKED, NULL);
        }

        break;
    }

    /* ════════════════════════════════════
     *  子页面: 每个 case 一个大括号
     *  先放返回按钮, 再放页面内容
     * ════════════════════════════════════ */

    case PAGE_WIFI: {
        add_back_btn(lv_scr_act());

        /* ── WiFi 开关行 ── */
        lv_obj_t * wifi_label = lv_label_create(lv_scr_act());
        lv_label_set_text(wifi_label, "WiFi  Switch");
        lv_obj_align(wifi_label, LV_ALIGN_TOP_LEFT, 20, 50);

        lv_obj_t * wifi_sw = lv_switch_create(lv_scr_act());
        lv_obj_align(wifi_sw, LV_ALIGN_TOP_RIGHT, -20, 40);

        /* 从持久状态恢复 */
        if (wifi_on) lv_obj_add_state(wifi_sw, LV_STATE_CHECKED);

        /* 状态变化时自动保存 */
        lv_obj_add_event_cb(wifi_sw, wifi_switch_cb,
                            LV_EVENT_VALUE_CHANGED, NULL);

        /* ── 数据发送按钮 ── */
        static const char * btn_texts[] = {
#if LV_USE_CHINESE_FONT
            "发送温度数据", "发送湿度数据","发送光照数据","发送全部数据"
#else
            "Send Data", 
						"Get OTA","Get Weather"
//					"Send Humi", "Send Light", "Send Dark"
#endif
        };
				
				int i;
        for (i = 0; i < 3; i++) {
            lv_obj_t * btn = lv_btn_create(lv_scr_act());
            lv_obj_set_size(btn, 200, 36);
            lv_obj_align(btn, LV_ALIGN_CENTER, 0, (i - 1) * 50);

            lv_obj_t * label = lv_label_create(btn);
            lv_label_set_text(label, btn_texts[i]);
            lv_obj_center(label);

            lv_obj_add_event_cb(btn, Wifi_btn_callback, LV_EVENT_PRESSED,
                    (void *)(uintptr_t)(i + 1));   // Send Data=1, Get OTA=2

        }
        // lv_obj_t * btn1 = lv_btn_create(lv_scr_act());

        break;
    }

    case PAGE_BLE: {
        add_back_btn(lv_scr_act());

        /* ── BLE 开关行 ── */
        lv_obj_t * ble_label = lv_label_create(lv_scr_act());
        lv_label_set_text(ble_label, "BLE  Switch");
        lv_obj_align(ble_label, LV_ALIGN_TOP_LEFT, 20, 50);

        lv_obj_t * ble_sw = lv_switch_create(lv_scr_act());
        lv_obj_align(ble_sw, LV_ALIGN_TOP_RIGHT, -20, 40);

        if (ble_on) lv_obj_add_state(ble_sw, LV_STATE_CHECKED);
        lv_obj_add_event_cb(ble_sw, ble_switch_cb,
                            LV_EVENT_VALUE_CHANGED, NULL);

        /* ── RST 按钮 ── */
        lv_obj_t * rst_btn = lv_btn_create(lv_scr_act());
        lv_obj_set_size(rst_btn, 120, 40);
        lv_obj_align(rst_btn, LV_ALIGN_CENTER, 0, 60);

        lv_obj_t * rst_label = lv_label_create(rst_btn);
        lv_label_set_text(rst_label, "RST");
        lv_obj_center(rst_label);

        break;
    }

    case PAGE_LIGHT: {
        add_back_btn(lv_scr_act());

        //恢复任务
        vTaskResume(App_Task_RGB_LED_Handle);

        /* ── R 通道 ── */
        {
            lv_obj_t * label_r = lv_label_create(lv_scr_act());
            lv_label_set_text(label_r, "R:");
            lv_obj_align(label_r, LV_ALIGN_TOP_LEFT, 15, 55);

            lv_obj_t * slider_r = lv_slider_create(lv_scr_act());
            lv_obj_set_size(slider_r, 170, 10);
            lv_obj_align(slider_r, LV_ALIGN_TOP_LEFT, 40, 55);
            lv_slider_set_range(slider_r, 0, 999);
            lv_slider_set_value(slider_r, RGB_LED_SET.r_val, LV_ANIM_OFF);

            lv_obj_t * val_r = lv_label_create(lv_scr_act());
            lv_label_set_text_fmt(val_r, "%d", RGB_LED_SET.r_val);
            lv_obj_align(val_r, LV_ALIGN_TOP_LEFT, 40, 72);
            lv_obj_set_user_data(slider_r, val_r);
            lv_obj_add_event_cb(slider_r, slider_r_cb,
                                LV_EVENT_VALUE_CHANGED, NULL);
        }

        /* ── G 通道 ── */
        {
            lv_obj_t * label_g = lv_label_create(lv_scr_act());
            lv_label_set_text(label_g, "G:");
            lv_obj_align(label_g, LV_ALIGN_TOP_LEFT, 15, 135);

            lv_obj_t * slider_g = lv_slider_create(lv_scr_act());
            lv_obj_set_size(slider_g, 170, 10);
            lv_obj_align(slider_g, LV_ALIGN_TOP_LEFT, 40, 135);
            lv_slider_set_range(slider_g, 0, 999);
            lv_slider_set_value(slider_g, RGB_LED_SET.g_val, LV_ANIM_OFF);

            lv_obj_t * val_g = lv_label_create(lv_scr_act());
            lv_label_set_text_fmt(val_g, "%d", RGB_LED_SET.g_val);
            lv_obj_align(val_g, LV_ALIGN_TOP_LEFT, 40, 152);
            lv_obj_set_user_data(slider_g, val_g);
            lv_obj_add_event_cb(slider_g, slider_g_cb,
                                LV_EVENT_VALUE_CHANGED, NULL);
        }

        /* ── B 通道 ── */
        {
            lv_obj_t * label_b = lv_label_create(lv_scr_act());
            lv_label_set_text(label_b, "B:");
            lv_obj_align(label_b, LV_ALIGN_TOP_LEFT, 15, 215);

            lv_obj_t * slider_b = lv_slider_create(lv_scr_act());
            lv_obj_set_size(slider_b, 170, 10);
            lv_obj_align(slider_b, LV_ALIGN_TOP_LEFT, 40, 215);
            lv_slider_set_range(slider_b, 0, 999);
            lv_slider_set_value(slider_b, RGB_LED_SET.b_val, LV_ANIM_OFF);

            lv_obj_t * val_b = lv_label_create(lv_scr_act());
            lv_label_set_text_fmt(val_b, "%d", RGB_LED_SET.b_val);
            lv_obj_align(val_b, LV_ALIGN_TOP_LEFT, 40, 232);
            lv_obj_set_user_data(slider_b, val_b);
            lv_obj_add_event_cb(slider_b, slider_b_cb,
                                LV_EVENT_VALUE_CHANGED, NULL);
        }

        break;
    }

    case PAGE_HEARTBEAT: {
        add_back_btn(lv_scr_act());

        /* ---- 在此添加心跳页面控件 ---- */
        //恢复心跳检测任务
       vTaskResume(App_Task_HeartBeat_Handle);

       BTN_categories = HEARTBEAT_BTN;

       //等待消息队列
       xQueueReceive(HeartBeat_Data_Queue, &heart_value, 0);

        lv_obj_t * obj1 = lv_obj_create(lv_scr_act());
        lv_obj_set_size(obj1, 240, 260);
        //设置obj的坐标
        lv_obj_align(obj1, LV_ALIGN_CENTER, 0, 20);

        //设置一个圆弧
        heart_arc = lv_arc_create(obj1);
        //设置背景弧度
        lv_arc_set_bg_angles(heart_arc, 135, 45);
        //设置位置
        lv_obj_align(heart_arc, LV_ALIGN_CENTER, 0, 0);
        //设置范围
        lv_arc_set_range(heart_arc, 0, 200);
        //设置进度
        lv_arc_set_value(heart_arc, heart_value);
        /* 1. 移除旋钮(Knob)的样式，使其不可见 */
        lv_obj_remove_style(heart_arc, NULL, LV_PART_KNOB);
        /* 2. 移除可点击标志，禁用手动调整 */
        // lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_clear_flag(heart_arc, LV_OBJ_FLAG_CLICKABLE);

        heart_value_label = lv_label_create(obj1);
        lv_label_set_text_fmt(heart_value_label, "Heart: %d",heart_value);
        lv_arc_set_value(heart_arc, heart_value);
        //设置文字的大小
        lv_obj_set_style_text_font(heart_value_label, &lv_font_montserrat_16, LV_PART_MAIN);
        lv_obj_align(heart_value_label, LV_ALIGN_CENTER, 0, 0);

        lv_obj_t * heart_label = lv_label_create(obj1);
        lv_label_set_text(heart_label, "Please put your finger\n on the sensor");
        lv_obj_align(heart_label, LV_ALIGN_CENTER, 0, 70);

         static lv_timer_t *heartbeat_timer = NULL;
        if (heartbeat_timer == NULL) {
            heartbeat_timer = lv_timer_create(function_refresh_cb, 200, NULL);  // 200ms刷一次
        }
        break;
    }

    case PAGE_CLOCK: {
        add_back_btn(lv_scr_act());

        const char* dropdown_options[] = {
            "2020\n2021\n2022\n2023\n2024\n2025\n2026\n2027\n2028\n2029\n2030",
            "1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12",
            "1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23\n24\n25\n26\n27\n28\n29\n30\n31",
            "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23",
            "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23\n24\n25\n26\n27\n28\n29\n30\n31\n32\n33\n34\n35\n36\n37\n38\n39\n40\n41\n42\n43\n44\n45\n46\n47\n48\n49\n50\n51\n52\n53\n54\n55\n56\n57\n58\n59"
        };


        lv_obj_t * label_time = lv_label_create(lv_scr_act());
        lv_label_set_text(label_time, "SELECT  TIME");
        lv_obj_align(label_time, LV_ALIGN_TOP_MID, 10, 10);

        lv_obj_t * obj1 = lv_obj_create(lv_scr_act());
        lv_obj_set_size(obj1, 220, 240);
        lv_obj_align(obj1, LV_ALIGN_CENTER, 0, 0);

        //设置年的下拉项目
        lv_obj_t * obj_year = lv_obj_create(obj1);
        lv_obj_set_size(obj_year, 200-12, 40);
        lv_obj_align(obj_year, LV_ALIGN_TOP_MID, 0, 0);
        lv_obj_t * year_label = lv_label_create(obj_year);
        lv_label_set_text(year_label, "YEAR:");
        lv_obj_align(year_label, LV_ALIGN_LEFT_MID, 0, 0);
        //设置下拉框
        lv_obj_t * year_dropdown = lv_dropdown_create(obj_year);
        //设置大小和位置
        lv_obj_set_size(year_dropdown,80, 30);
        lv_obj_align(year_dropdown, LV_ALIGN_RIGHT_MID, 10, 0);
        lv_dropdown_set_options(year_dropdown, dropdown_options[0]);
        //设置默认项
        lv_dropdown_set_selected(year_dropdown,(Current_Time.year - 2020));
          // 1.隐藏滚动条
        lv_obj_set_scrollbar_mode(obj_year, LV_SCROLLBAR_MODE_OFF);
        // 可选：关闭滚动功能，禁止滑动
        lv_obj_set_scroll_dir(obj_year, LV_DIR_NONE);

         lv_obj_t * obj_month = lv_obj_create(obj1);
        lv_obj_set_size(obj_month, 200-12, 40);
        lv_obj_align(obj_month, LV_ALIGN_TOP_MID, 0, 50);
        lv_obj_t * month_label = lv_label_create(obj_month);
        lv_label_set_text(month_label, "MONTH:");
        lv_obj_align(month_label, LV_ALIGN_LEFT_MID, 0, 0);
        lv_obj_t * month_dropdown = lv_dropdown_create(obj_month);
        lv_obj_set_size(month_dropdown,80, 30);
        lv_obj_align(month_dropdown, LV_ALIGN_RIGHT_MID, 10, 0);
        lv_dropdown_set_options(month_dropdown, dropdown_options[1]);
        //设置默认项
        lv_dropdown_set_selected(month_dropdown,(Current_Time.month - 1));
          // 1.隐藏滚动条
        lv_obj_set_scrollbar_mode(obj_month, LV_SCROLLBAR_MODE_OFF);
        // 可选：关闭滚动功能，禁止滑动
        lv_obj_set_scroll_dir(obj_month, LV_DIR_NONE);

        lv_obj_t * obj_day = lv_obj_create(obj1);
        lv_obj_set_size(obj_day, 200-12, 40);
        lv_obj_align(obj_day, LV_ALIGN_TOP_MID, 0, 50+50);
        lv_obj_t * day_label = lv_label_create(obj_day);
        lv_label_set_text(day_label, "DAY:");
        lv_obj_align(day_label, LV_ALIGN_LEFT_MID, 0, 0);
        lv_obj_t * day_dropdown = lv_dropdown_create(obj_day);
        lv_obj_set_size(day_dropdown,80, 30);
        lv_obj_align(day_dropdown, LV_ALIGN_RIGHT_MID, 10, 0);
        lv_dropdown_set_options(day_dropdown, dropdown_options[2]);
        lv_dropdown_set_selected(day_dropdown,(Current_Time.day - 1));
          // 1.隐藏滚动条
        lv_obj_set_scrollbar_mode(obj_day, LV_SCROLLBAR_MODE_OFF);
        // 可选：关闭滚动功能，禁止滑动
        lv_obj_set_scroll_dir(obj_day, LV_DIR_NONE);

        lv_obj_t * obj_hour = lv_obj_create(obj1);
        lv_obj_set_size(obj_hour, 200-12, 40);
        lv_obj_align(obj_hour, LV_ALIGN_TOP_MID, 0, 50+50+50);
        lv_obj_t * hour_label = lv_label_create(obj_hour);
        lv_label_set_text(hour_label, "HOUR:");
        lv_obj_align(hour_label, LV_ALIGN_LEFT_MID, 0, 0);
        lv_obj_t * hour_dropdown = lv_dropdown_create(obj_hour);
        lv_obj_set_size(hour_dropdown,80, 30);
        lv_obj_align(hour_dropdown, LV_ALIGN_RIGHT_MID, 10, 0);
        lv_dropdown_set_options(hour_dropdown, dropdown_options[3]);
        lv_dropdown_set_selected(hour_dropdown,(Current_Time.hour));
           // 1.隐藏滚动条
        lv_obj_set_scrollbar_mode(obj_hour, LV_SCROLLBAR_MODE_OFF);
        // 可选：关闭滚动功能，禁止滑动
        lv_obj_set_scroll_dir(obj_hour, LV_DIR_NONE);

        lv_obj_t * obj_minute = lv_obj_create(obj1);
        lv_obj_set_size(obj_minute, 200-12, 40);
        lv_obj_align(obj_minute, LV_ALIGN_TOP_MID, 0, 50+50+50+50);
        lv_obj_t * minute_label = lv_label_create(obj_minute);
        lv_label_set_text(minute_label, "MINUTE:");
        lv_obj_align(minute_label, LV_ALIGN_LEFT_MID, 0, 0);
        lv_obj_t * minute_dropdown = lv_dropdown_create(obj_minute);
        lv_obj_set_size(minute_dropdown,80, 30);
        lv_obj_align(minute_dropdown, LV_ALIGN_RIGHT_MID, 10, 0);
        lv_dropdown_set_options(minute_dropdown, dropdown_options[4]);
        lv_dropdown_set_selected(minute_dropdown,(Current_Time.minute));
          // 1.隐藏滚动条
        lv_obj_set_scrollbar_mode(obj_minute, LV_SCROLLBAR_MODE_OFF);
          // 可选：关闭滚动功能，禁止滑动
        lv_obj_set_scroll_dir(obj_minute, LV_DIR_NONE);

        //设置按钮
        lv_obj_t * btn_ok = lv_btn_create(lv_scr_act());
        lv_obj_set_size(btn_ok, 80, 30);
        lv_obj_align(btn_ok, LV_ALIGN_BOTTOM_LEFT, 16, -4);
        lv_obj_t * label_ok = lv_label_create(btn_ok);
        lv_label_set_text(label_ok, "Confirm");
        lv_obj_align(label_ok, LV_ALIGN_CENTER, 0, 0);

        lv_obj_t * btn_ok1 = lv_btn_create(lv_scr_act());
        lv_obj_set_size(btn_ok1, 80, 30);
        lv_obj_align(btn_ok1, LV_ALIGN_BOTTOM_RIGHT, -16, -4);
        lv_obj_t * label_ok1 = lv_label_create(btn_ok1);
        lv_label_set_text(label_ok1, "Sync");
        lv_obj_align(label_ok1, LV_ALIGN_CENTER, 0, 0);

        clock_dropdowns[0] = year_dropdown;
        clock_dropdowns[1] = month_dropdown;
        clock_dropdowns[2] = day_dropdown;
        clock_dropdowns[3] = hour_dropdown;
        clock_dropdowns[4] = minute_dropdown;

        lv_obj_add_event_cb(btn_ok, btn_ok_event_cb, LV_EVENT_CLICKED, NULL);

        lv_obj_add_event_cb(btn_ok1, btn_ok1_event_cb, LV_EVENT_CLICKED, NULL);


        break;
    }

    case PAGE_ALARM: {
        add_back_btn(lv_scr_act());

        /* ---- 在此添加闹钟页面控件 ---- */
        add_back_btn(lv_scr_act());

        /* ---- 在此添加闹钟页面控件 ---- */
         lv_obj_t *alarm_page = lv_obj_create(lv_scr_act());
        lv_obj_set_size(alarm_page, 240, 260);
        lv_obj_align(alarm_page, LV_ALIGN_CENTER, 0, 26);

          // 1.隐藏滚动条
        lv_obj_set_scrollbar_mode(alarm_page, LV_SCROLLBAR_MODE_OFF);
        // 可选：关闭滚动功能，禁止滑动
        lv_obj_set_scroll_dir(alarm_page, LV_DIR_NONE);


        /* 2. 顶部：显示当前时间（示例固定为 12:30，实际可获取RTC） */
    lv_obj_t *time_label = lv_label_create(alarm_page);
    // lv_label_set_text(time_label, "12:30");
    lv_label_set_text_fmt(time_label, "Time: %02d:%02d", Current_Time.hour, Current_Time.minute);
    lv_obj_set_style_text_color(time_label, lv_color_black(), LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(time_label, &lv_font_montserrat_28, LV_STATE_DEFAULT);
    lv_obj_align(time_label, LV_ALIGN_TOP_MID, 0, -10);


      hour_roller = lv_roller_create(alarm_page);
    lv_roller_set_options(hour_roller,
        "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23",
        LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(hour_roller, 3);           // 显示3行，中间高亮
    lv_obj_set_width(hour_roller, 70);
    lv_obj_set_height(hour_roller, 100);
    lv_obj_align(hour_roller, LV_ALIGN_TOP_MID, -40, 40);
    /* 设置选中项样式（高亮） */
    lv_obj_set_style_text_color(hour_roller, lv_color_white(), LV_PART_SELECTED);
    lv_obj_set_style_bg_color(hour_roller, lv_color_hex(0x16213e), LV_PART_SELECTED);
    lv_obj_set_style_bg_opa(hour_roller, LV_OPA_COVER, LV_PART_SELECTED);

    /* 冒号标签 */
    lv_obj_t *colon_label = lv_label_create(alarm_page);
    lv_label_set_text(colon_label, ":");
    lv_obj_set_style_text_color(colon_label, lv_color_black(), LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(colon_label, &lv_font_montserrat_28, LV_STATE_DEFAULT);
    lv_obj_align_to(colon_label, hour_roller, LV_ALIGN_OUT_RIGHT_MID, 5, 0);

    /* 分钟滚轮（0~59） */
    min_roller = lv_roller_create(alarm_page);
    lv_roller_set_options(min_roller,
        "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23\n24\n25\n26\n27\n28\n29\n30\n31\n32\n33\n34\n35\n36\n37\n38\n39\n40\n41\n42\n43\n44\n45\n46\n47\n48\n49\n50\n51\n52\n53\n54\n55\n56\n57\n58\n59",
        LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(min_roller, 3);
    lv_obj_set_width(min_roller, 70);
    lv_obj_set_height(min_roller, 100);
    lv_obj_align_to(min_roller, colon_label, LV_ALIGN_OUT_RIGHT_MID, 5, 0);
    /* 同样设置选中样式 */
    lv_obj_set_style_text_color(min_roller, lv_color_white(), LV_PART_SELECTED);
    lv_obj_set_style_bg_color(min_roller, lv_color_hex(0x16213e), LV_PART_SELECTED);
    lv_obj_set_style_bg_opa(min_roller, LV_OPA_COVER, LV_PART_SELECTED);


    //设置滚轮
    lv_roller_set_selected(min_roller,min_selected, LV_ANIM_OFF);
    lv_roller_set_selected(hour_roller,hour_selected, LV_ANIM_OFF);

    //添加一个SWITCH的开关
    lv_obj_t *switch_obj = lv_switch_create(alarm_page);
    lv_obj_align(switch_obj, LV_ALIGN_BOTTOM_MID, -20, -38);
    lv_obj_add_event_cb(switch_obj, Alarm_switch_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t * label_switch = lv_label_create(alarm_page);
    lv_label_set_text(label_switch, "ON/OFF");
    lv_obj_align_to(label_switch, switch_obj, LV_ALIGN_OUT_RIGHT_MID, 5, 0);


    //添加一个按钮
    lv_obj_t * btn_ok = lv_btn_create(alarm_page);
    lv_obj_set_size(btn_ok, 80, 30);
    lv_obj_align(btn_ok, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_obj_t * label_ok = lv_label_create(btn_ok);
    lv_label_set_text(label_ok, "Confirm");
    lv_obj_align(label_ok, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_event_cb(btn_ok, Alarm_Btn_event_cb, LV_EVENT_CLICKED, NULL);
        break;
    }
    }
}

/* ────────────────────────────
 *  公开入口
 * ──────────────────────────── */
void Tem_Setting_UI(void)
{
    nav_to(PAGE_LIST);
}
