#include "../UI_Core/ui_manager.h"
#include <stdio.h>

static lv_obj_t *g_scr = NULL;

// 用于返回上一页的辅助
extern const UI_Page_t Page_Launcher;

// ==========================================
// 1. 事件回调
// ==========================================
static void event_back_click(lv_event_t *e)
{
    // 点击屏幕任意位置，调用核心的 GoBack
    UI_Manager_GoBack(); 
}
// ==========================================
// 2. 页面构建
// ==========================================
// params: 期望是一个字符串 (const char*)，表示 APP 名字
static void Init(void *params) 
{
    const char *title_text = (params != NULL) ? (const char *)params : "Unknown App";

    g_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(g_scr, lv_color_black(), 0);
    lv_obj_add_event_cb(g_scr, event_back_click, LV_EVENT_CLICKED, NULL);

    // 1. 标题 (App Name)
    lv_obj_t *label_title = lv_label_create(g_scr);
    lv_label_set_text(label_title, title_text);
    lv_obj_set_style_text_font(label_title, &lv_font_montserrat_28, 0); // 用大字体
    lv_obj_set_style_text_color(label_title, lv_color_hex(0x00FF00), 0); // 赛博绿
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 40);

    // 2. 模拟的文本内容
    lv_obj_t *label_info = lv_label_create(g_scr);
    lv_label_set_text(label_info, 
        "System Status: RUNNING\n"
        "----------------------\n"
        "CPU Load:  12%\n"
        "Mem Usage: 45%\n"
        "Temp:      42C\n"
        "\n"
        "> Waiting for command...\n"
        "> _"
    );
    lv_obj_set_style_text_font(label_info, &lv_font_montserrat_16, 0); // 用等宽字体更好，但先用这个
    lv_obj_set_style_text_color(label_info, lv_color_white(), 0);
    lv_obj_align(label_info, LV_ALIGN_CENTER, 0, 20);

    // 3. 提示
    lv_obj_t *label_hint = lv_label_create(g_scr);
    lv_label_set_text(label_hint, "[ Tap Screen to Back ]");
    lv_obj_set_style_text_color(label_hint, lv_palette_main(LV_PALETTE_GREY), 0);
    lv_obj_align(label_hint, LV_ALIGN_BOTTOM_MID, 0, -20);
}

static void Enter(void) 
{
    lv_scr_load(g_scr);
}

static void Exit(void) 
{
    // 简单粗暴：退出时直接删掉整个屏幕，省内存
    // 下次进来 Init 会重新创建
    if(g_scr) lv_obj_del(g_scr); 
    g_scr = NULL;
}

const UI_Page_t Page_Detail = {
    .name = "Detail",
    .init = Init,
    .enter = Enter,
    .exit = Exit
};