// 注意：这里只引用核心管理器和数据模型，不引用自己的 .h
#include "../UI_Core/ui_manager.h"
#include "../UI_Core/ui_model.h" 
#include <stdio.h>

// ==========================================
// 私有对象 & 变量 (全部 static，对外界不可见)
// ==========================================
static lv_obj_t *g_scr = NULL;
static lv_obj_t *g_chart = NULL;
static lv_chart_series_t *g_ser1 = NULL;
static lv_timer_t *g_timer_refresh = NULL;

// ==========================================
// 定时器逻辑 (保持不变)
// ==========================================

static void event_back_click_handler(lv_event_t *e)
{
    UI_Manager_GoBack();
}

static void timer_chart_update_cb(lv_timer_t *t)
{
    if (!g_chart || !g_ser1) return;
    const System_Model_t *sys_data = UI_Model_Get();
    
    // 简单的搬运逻辑
    for(int i=0; i<460; i++) {
        g_ser1->y_points[i] = (lv_coord_t)sys_data->wave_ch1[i];
    }
    lv_chart_refresh(g_chart);
}

// ==========================================
// 生命周期 (Init, Enter, Exit) - 保持不变
// ==========================================
static void Init(void *params) 
{
    g_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(g_scr, lv_color_hex(0x000000), 0);
    
    // --- Chart 创建逻辑 (同上回) ---
    g_chart = lv_chart_create(g_scr);
    lv_obj_set_size(g_chart, 420, 300);
    lv_obj_align(g_chart, LV_ALIGN_CENTER, 0, 0);
    lv_chart_set_type(g_chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(g_chart, 460);
//    lv_chart_set_update_mode(g_chart, LV_CHART_UPDATE_MODE_DIRECT);
    lv_chart_set_range(g_chart, LV_CHART_AXIS_PRIMARY_Y, 0, 4095);
    
    // 风格
    lv_obj_set_style_bg_opa(g_chart, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(g_chart, lv_color_hex(0x444444), 0);
    lv_obj_set_style_border_width(g_chart, 2, 0);
    
    // 数据线
    g_ser1 = lv_chart_add_series(g_chart, lv_color_hex(0x00FFFF), LV_CHART_AXIS_PRIMARY_Y);
    lv_obj_set_style_line_width(g_chart, 2, LV_PART_ITEMS);
    lv_obj_set_style_size(g_chart, 0, LV_PART_INDICATOR); // 无点模式

    // 标题
    lv_obj_t *lbl = lv_label_create(g_scr);
    lv_label_set_text(lbl, "CH1: 200mV/div [Running]");
    lv_obj_set_style_text_color(lbl, lv_color_hex(0x00E5FF), 0);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 20, 50);
    // Let's add a back button!
    lv_obj_t *btn_back = lv_btn_create(g_scr);
    lv_obj_set_size(btn_back, 50, 50);
    lv_obj_align(btn_back, LV_ALIGN_TOP_LEFT, 10, 10); // 放在左上角
    lv_obj_set_style_bg_opa(btn_back, LV_OPA_TRANSP, 0); // 透明背景
    lv_obj_set_style_shadow_width(btn_back, 0, 0);       // 无阴影
    lv_obj_set_style_border_width(btn_back, 0, 0);       // 无边框

    // Add a back icon symbol
    lv_obj_t *label_back = lv_label_create(btn_back);
    lv_label_set_text(label_back, LV_SYMBOL_LEFT); // 左箭头图标
    lv_obj_set_style_text_font(label_back, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(label_back, lv_color_hex(0x00FFFF), 0); // 青色图标
    lv_obj_center(label_back);

    // Add event handler
    lv_obj_add_event_cb(btn_back, event_back_click_handler, LV_EVENT_CLICKED, NULL);
}

static void Enter(void) 
{
    lv_scr_load(g_scr);
    g_timer_refresh = lv_timer_create(timer_chart_update_cb, 33, NULL);
}

static void Exit(void) 
{
    if(g_timer_refresh) {
        lv_timer_del(g_timer_refresh);
        g_timer_refresh = NULL;
    }
    if(g_scr) lv_obj_del(g_scr);
    g_scr = NULL;
    g_chart = NULL;
    g_ser1 = NULL;
}

// ==========================================
// 全局页面对象 (唯一的对外接口)
// ==========================================
// 只要不加 static，它就是全局可见的，虽然没有 .h
const UI_Page_t Page_Oscilloscope = {
    .name = "Oscilloscope",
    .init = Init,
    .enter = Enter,
    .exit = Exit
};