#include "../UI_Core/ui_manager.h"
#include <stdio.h>

// =================================================================================
// 1. 样式定义
// =================================================================================
static lv_style_t style_cont;   // 设置项容器
static lv_style_t style_header; // 标题栏
static lv_style_t style_btn;    // 按钮/开关通用

static void _init_styles(void)
{
    static bool inited = false;
    if(inited) return;

    // --- 设置卡片容器 (玻璃质感) ---
    lv_style_init(&style_cont);
    lv_style_set_bg_color(&style_cont, lv_color_hex(0x181818));
    lv_style_set_bg_opa(&style_cont, LV_OPA_COVER);
    lv_style_set_radius(&style_cont, 12);
    lv_style_set_border_width(&style_cont, 1);
    lv_style_set_border_color(&style_cont, lv_color_hex(0x333333));
    lv_style_set_pad_all(&style_cont, 15);

    // --- 标题栏 ---
    lv_style_init(&style_header);
    lv_style_set_bg_opa(&style_header, LV_OPA_TRANSP);
    lv_style_set_border_width(&style_header, 0);
    lv_style_set_pad_bottom(&style_header, 10);

    // --- 返回按钮 ---
    lv_style_init(&style_btn);
    lv_style_set_bg_color(&style_btn, lv_color_hex(0x222222));
    lv_style_set_radius(&style_btn, 8);
    lv_style_set_text_color(&style_btn, lv_color_white());

    inited = true;
}

static lv_obj_t * g_scr = NULL;

// =================================================================================
// 2. 事件回调
// =================================================================================
static void _back_event_cb(lv_event_t * e)
{
    // 调用 UI 管理器的返回功能
    UI_Manager_GoBack();
}

static void _brightness_event_cb(lv_event_t * e)
{
    lv_obj_t * slider = lv_event_get_target(e);
    int val = lv_slider_get_value(slider);
    printf(">> [Settings] Brightness: %d%%\r\n", val);
    // 在这里调用你的 PWM 调节函数，例如:
    // LCD_Set_Backlight(val); 
}

static void _switch_event_cb(lv_event_t * e)
{
    lv_obj_t * sw = lv_event_get_target(e);
    bool state = lv_obj_has_state(sw, LV_STATE_CHECKED);
    printf(">> [Settings] Beep: %s\r\n", state ? "ON" : "OFF");
}

// =================================================================================
// 3. 组件构造器
// =================================================================================

// 创建一个设置项容器 (Label + Widget)
static lv_obj_t * create_setting_item(lv_obj_t * parent, const char * title, const char * sub_title)
{
    lv_obj_t * cont = lv_obj_create(parent);
    lv_obj_set_width(cont, LV_PCT(100));
    lv_obj_set_height(cont, LV_SIZE_CONTENT); // 高度自适应
    lv_obj_add_style(cont, &style_cont, 0);
    
    lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    // 左侧文字区域
    lv_obj_t * text_area = lv_obj_create(cont);
    lv_obj_set_size(text_area, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(text_area, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(text_area, 0, 0);
    lv_obj_set_style_pad_all(text_area, 0, 0);
    lv_obj_set_flex_flow(text_area, LV_FLEX_FLOW_COLUMN);

    lv_obj_t * lbl_title = lv_label_create(text_area);
    lv_label_set_text(lbl_title, title);
    lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(lbl_title, lv_color_white(), 0);

    lv_obj_t * lbl_sub = lv_label_create(text_area);
    lv_label_set_text(lbl_sub, sub_title);
    lv_obj_set_style_text_font(lbl_sub, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(lbl_sub, lv_color_hex(0x888888), 0);

    return cont; // 返回容器，以便往里面塞 Slider 或 Switch
}

// 构造系统信息面板
static void create_sys_info_panel(lv_obj_t * parent)
{
    lv_obj_t * cont = lv_obj_create(parent);
    lv_obj_set_width(cont, LV_PCT(100));
    lv_obj_set_height(cont, 120);
    lv_obj_add_style(cont, &style_cont, 0);
    lv_obj_set_style_bg_color(cont, lv_color_hex(0x101015), 0); // 更深一点的底色
    lv_obj_set_style_border_color(cont, lv_color_hex(0x00FFAA), 0); // 极光青边框

    // 标题
    lv_obj_t * title = lv_label_create(cont);
    lv_label_set_text(title, "CORE MONITOR");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00FFAA), 0);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 0, 0);

    // 内容 (模拟数据)
    lv_obj_t * info = lv_label_create(cont);
    lv_label_set_text(info, "CPU: 480MHz  |  Load: 12%\n"
                            "RAM: 64/512K |  AXI: OK\n"
                            "Vbat: 4.12V  |  Temp: 42C");
    lv_obj_set_style_text_font(info, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(info, lv_color_white(), 0);
    lv_obj_set_style_text_line_space(info, 8, 0);
    lv_obj_align(info, LV_ALIGN_CENTER, 0, 10);
}

// =================================================================================
// 4. 页面初始化
// =================================================================================
static void Init(void *params)
{
    (void)params;
    _init_styles();

    g_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(g_scr, lv_color_black(), 0);

    // --- 1. 头部 (Header) ---
    lv_obj_t * header = lv_obj_create(g_scr);
    lv_obj_set_size(header, 460, 60);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_opa(header, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(header, 0, 0);
    lv_obj_set_style_pad_hor(header, 20, 0);
    lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(header, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    // 返回按钮
    lv_obj_t * btn_back = lv_btn_create(header);
    lv_obj_set_size(btn_back, 40, 40);
    lv_obj_add_style(btn_back, &style_btn, 0);
    lv_obj_t * lbl_back = lv_label_create(btn_back);
    lv_label_set_text(lbl_back, LV_SYMBOL_LEFT);
    lv_obj_center(lbl_back);
    lv_obj_add_event_cb(btn_back, _back_event_cb, LV_EVENT_CLICKED, NULL);

    // 页面标题
    lv_obj_t * title = lv_label_create(header);
    lv_label_set_text(title, "SYSTEM PARAM");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_set_style_pad_left(title, 20, 0);

    // --- 2. 内容滚动区 (List) ---
    lv_obj_t * list = lv_obj_create(g_scr);
    lv_obj_set_size(list, 460, 400); // 剩下空间
    lv_obj_align(list, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_opa(list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(list, 0, 0);
    lv_obj_set_style_pad_all(list, 20, 0);
    lv_obj_set_style_pad_row(list, 15, 0); // item 间距
    
    // 列表布局
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_SCROLL_ELASTIC);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_OFF);

    // --- Item 1: 亮度调节 ---
    lv_obj_t * item_bright = create_setting_item(list, "Brightness", "Screen backlight level");
    
    lv_obj_t * slider = lv_slider_create(item_bright);
    lv_obj_set_width(slider, 150);
    lv_slider_set_value(slider, 80, LV_ANIM_OFF);
    // 赛博滑块样式
    lv_obj_set_style_bg_color(slider, lv_color_hex(0x444444), LV_PART_MAIN);
    lv_obj_set_style_bg_color(slider, lv_color_hex(0x00FFFF), LV_PART_INDICATOR); // 亮蓝
    lv_obj_set_style_bg_color(slider, lv_color_white(), LV_PART_KNOB); 
    lv_obj_add_event_cb(slider, _brightness_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // --- Item 2: 按键音 ---
    lv_obj_t * item_beep = create_setting_item(list, "Beep Sound", "Feedback on touch");
    
    lv_obj_t * sw = lv_switch_create(item_beep);
    lv_obj_add_state(sw, LV_STATE_CHECKED); // 默认开
    // 赛博开关样式
    lv_obj_set_style_bg_color(sw, lv_color_hex(0x00FF00), LV_PART_INDICATOR | LV_STATE_CHECKED); // 亮绿
    lv_obj_add_event_cb(sw, _switch_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // --- Item 3: 监控面板 ---
    create_sys_info_panel(list);

    // --- Item 4: 固件版本 ---
    lv_obj_t * item_ver = create_setting_item(list, "Firmware", "Build: 2024.05.20_Beta");
    // 右边放个 Check 按钮
    lv_obj_t * btn_check = lv_btn_create(item_ver);
    lv_obj_set_height(btn_check, 30);
    lv_obj_set_style_bg_color(btn_check, lv_color_hex(0x333333), 0);
    lv_obj_t * l_chk = lv_label_create(btn_check);
    lv_label_set_text(l_chk, "Check");
    lv_obj_center(l_chk);
}

static void Enter(void) { if (g_scr) lv_scr_load(g_scr); }
static void Exit(void) { if (g_scr) { lv_obj_del(g_scr); g_scr = NULL; } }

const UI_Page_t Page_Settings = {
    .name = "Settings",
    .init = Init,
    .enter = Enter,
    .exit = Exit
};