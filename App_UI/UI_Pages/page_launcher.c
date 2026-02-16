#include "../UI_Core/ui_manager.h"
#include <stdio.h>
#include <stdlib.h>

// =================================================================================
// 1. 数据结构与配置
// =================================================================================

// --- 左侧协议数据 ---
typedef struct {
    const char *name;
    const char *desc;
    uint32_t color_on;
} Protocol_t;

static const Protocol_t PROTOCOLS[] = {
    {"CAN",  "ISO11898", 0xFF0055}, // 赛博红
    {"TTL",  "UART 3V3", 0x00FFFF}, // 科技蓝
    {"485",  "Diff Sig", 0xFFD700}, // 工业黄
    {"232",  "DB9 Std",  0x00FF00}, // 黑客绿
    {"DAP",  "SWD Dbg",  0xBD00FF}  // 魅影紫
};

// --- 右侧工具数据 ---
typedef struct {
    const char *name;
    const char *icon;
    uint32_t color;
    const UI_Page_t *page;
} Tool_App_t;

extern const UI_Page_t Page_Oscilloscope;
extern const UI_Page_t Page_Anim_Test;
extern const UI_Page_t Page_Detail;
extern const UI_Page_t Page_Settings;

static const Tool_App_t TOOLS[] = {
    {"Scope",    LV_SYMBOL_EYE_OPEN, 0xFF0055, &Page_Oscilloscope},
    {"PWM",      LV_SYMBOL_SHUFFLE,  0xFFD700, NULL},
    {"Logic",    LV_SYMBOL_CHARGE,   0x00FF00, NULL},
    {"Volt",     LV_SYMBOL_LOOP,     0x00FFFF, NULL},
    {"Sniffer",  LV_SYMBOL_WIFI,     0xBD00FF, NULL}
};

// --- 上下 Bento 数据 ---
typedef struct {
    const char *name;
    const char *icon;
    uint32_t color_start;
    uint32_t color_end;
    const UI_Page_t *page;
    int col_span;
} System_App_t;

static const System_App_t TOP_APPS[] = {
    {"Settings", LV_SYMBOL_SETTINGS, 0x888888, 0x444444, &Page_Settings, 1},
    {"System",   LV_SYMBOL_SD_CARD,  0x00FFAA, 0x005544, NULL,           1},
    {"WiFi",     LV_SYMBOL_WIFI,     0x00FFFF, 0x0055AA, NULL,           1}
};

static const System_App_t BOTTOM_APPS[] = {
    {"Games",    LV_SYMBOL_PLAY,     0xFF00AA, 0x880055, &Page_Anim_Test, 1},
    {"Files",    LV_SYMBOL_DRIVE,    0xBD00FF, 0x550088, NULL,            1},
    {"Help",     LV_SYMBOL_WARNING,  0xFFA500, 0x884400, NULL,            1}
};

// =================================================================================
// 2. 全局与静态变量
// =================================================================================
static lv_obj_t * g_scr = NULL;

// 核心组件
static lv_obj_t * g_core_btn = NULL;
static lv_obj_t * g_core_status = NULL;
static lv_obj_t * g_core_icon = NULL;

// 布局容器 (用于入场动画)
static lv_obj_t * g_panel_left = NULL;
static lv_obj_t * g_panel_right = NULL;
static lv_obj_t * g_panel_top = NULL;
static lv_obj_t * g_panel_bottom = NULL;

// 状态控制
static bool g_power_on = false;
static int g_selected_proto_idx = -1;
static lv_obj_t * g_proto_btns[5] = {0};

// 样式对象
static lv_style_t style_bento;
static lv_style_t style_small;
static lv_style_t style_pressed;
static lv_style_t style_core;

// =================================================================================
// 3. 函数原型声明 (Code Cleanup)
// =================================================================================
static void _init_styles(void);
static void create_bento_btn(lv_obj_t * parent, const System_App_t * info, int col, int row);
static void build_left_panel(lv_obj_t * parent);
static void build_right_panel(lv_obj_t * parent);
static void build_core(lv_obj_t * parent);
static void play_intro_anim(void);
static void start_proto_anim(lv_obj_t * btn);
static void stop_proto_anim(lv_obj_t * btn);
static void update_core_state_and_anim(bool is_online);
static void _bento_click_event(lv_event_t * e);
static void _tool_click_event(lv_event_t * e);
static void _proto_click_event(lv_event_t * e);
static void _core_click_event(lv_event_t * e);

// =================================================================================
// 4. 样式初始化
// =================================================================================
static void _init_styles(void)
{
    static bool inited = false;
    if(inited) return;

    // --- Bento (功能键) ---
    lv_style_init(&style_bento);
    lv_style_set_radius(&style_bento, 14);
    lv_style_set_bg_opa(&style_bento, LV_OPA_COVER);
    lv_style_set_pad_all(&style_bento, 0);
    
    lv_style_set_border_width(&style_bento, 1);
    lv_style_set_border_color(&style_bento, lv_color_white());
    lv_style_set_border_opa(&style_bento, LV_OPA_20);
    
    // 白色微光阴影
    lv_style_set_shadow_color(&style_bento, lv_color_white());
    lv_style_set_shadow_width(&style_bento, 25);
    lv_style_set_shadow_opa(&style_bento, 40); // ~15%
    lv_style_set_shadow_spread(&style_bento, 1);
    lv_style_set_shadow_ofs_y(&style_bento, 4);

    // --- Small (侧边键) ---
    lv_style_init(&style_small);
    lv_style_set_radius(&style_small, 8);
    lv_style_set_bg_opa(&style_small, LV_OPA_COVER);
    lv_style_set_bg_color(&style_small, lv_color_hex(0x222222));
    lv_style_set_pad_all(&style_small, 0);

    lv_style_set_border_width(&style_small, 1);
    lv_style_set_border_color(&style_small, lv_color_white());
    lv_style_set_border_opa(&style_small, LV_OPA_10);
    
    lv_style_set_shadow_color(&style_small, lv_color_white());
    lv_style_set_shadow_width(&style_small, 20);
    lv_style_set_shadow_opa(&style_small, 40);
    lv_style_set_shadow_spread(&style_small, 1);
    lv_style_set_shadow_ofs_y(&style_small, 3);

    // --- Pressed (按下态) ---
    lv_style_init(&style_pressed);
    lv_style_set_shadow_width(&style_pressed, 0);
    lv_style_set_shadow_spread(&style_pressed, 0);
    lv_style_set_translate_y(&style_pressed, 2);

    // --- Core (核心) ---
    lv_style_init(&style_core);
    lv_style_set_radius(&style_core, LV_RADIUS_CIRCLE);
    lv_style_set_bg_opa(&style_core, LV_OPA_COVER);
    
    // 垂直渐变背景
    lv_style_set_bg_grad_dir(&style_core, LV_GRAD_DIR_VER);
    lv_style_set_bg_color(&style_core, lv_color_hex(0x303030));
    lv_style_set_bg_grad_color(&style_core, lv_color_hex(0x000000));
    
    lv_style_set_border_width(&style_core, 4);
    lv_style_set_border_color(&style_core, lv_color_hex(0x333333));
    lv_style_set_pad_all(&style_core, 0);
    
    lv_style_set_shadow_spread(&style_core, 0);
    lv_style_set_shadow_width(&style_core, 0);

    inited = true;
}

// =================================================================================
// 5. 动画回调与控制
// =================================================================================

// Core 呼吸回调
static void _anim_core_opa_cb(void * var, int32_t v)
{
    lv_obj_set_style_shadow_opa((lv_obj_t*)var, v, 0);
    int border_opa = v + 80;
    if(border_opa > 255) border_opa = 255;
    lv_obj_set_style_border_opa((lv_obj_t*)var, border_opa, 0);
}

// 刷新 Core 状态
static void update_core_state_and_anim(bool is_online)
{
    if(!g_core_btn) return;
    
    lv_anim_del(g_core_btn, _anim_core_opa_cb);

    if (is_online) {
        // Online: 30px 光晕 + 青色
        lv_obj_set_style_border_color(g_core_btn, lv_color_hex(0x00FFFF), 0);
        lv_obj_set_style_border_width(g_core_btn, 6, 0);
        lv_obj_set_style_shadow_color(g_core_btn, lv_color_hex(0x00FFFF), 0);
        lv_obj_set_style_shadow_width(g_core_btn, 30, 0);
        
        lv_obj_set_style_bg_color(g_core_btn, lv_color_hex(0x006666), 0);
        lv_obj_set_style_bg_grad_color(g_core_btn, lv_color_hex(0x001122), 0);
        
        lv_label_set_text(g_core_status, "ONLINE");
        lv_obj_set_style_text_color(g_core_status, lv_color_hex(0x00FFFF), 0);
        lv_obj_set_style_text_color(g_core_icon, lv_color_hex(0x00FFFF), 0);
    } else {
        // Standby: 15px 光晕 + 红色
        lv_obj_set_style_border_color(g_core_btn, lv_color_hex(0xFF0055), 0);
        lv_obj_set_style_border_width(g_core_btn, 4, 0);
        lv_obj_set_style_shadow_color(g_core_btn, lv_color_hex(0xFF0055), 0);
        lv_obj_set_style_shadow_width(g_core_btn, 0, 0); 
        
        lv_obj_set_style_bg_color(g_core_btn, lv_color_hex(0x303030), 0);
        lv_obj_set_style_bg_grad_color(g_core_btn, lv_color_hex(0x000000), 0);
        
        lv_label_set_text(g_core_status, "STANDBY");
        lv_obj_set_style_text_color(g_core_status, lv_color_hex(0xFF0055), 0);
        lv_obj_set_style_text_color(g_core_icon, lv_color_hex(0xFF0055), 0);
    }

    if (is_online) {
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, g_core_btn);
        lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
        lv_anim_set_playback_time(&a, 1000); 
        lv_anim_set_time(&a, 1000);
        lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out); 
        
        lv_anim_set_exec_cb(&a, _anim_core_opa_cb);
        lv_anim_set_values(&a, 60, 255); 
        lv_anim_start(&a);
    }
}

// 协议流光回调
static void _anim_proto_grad_cb(void * var, int32_t v)
{
    lv_obj_set_style_bg_main_stop((lv_obj_t*)var, 255 - v, 0);
    lv_obj_set_style_bg_grad_stop((lv_obj_t*)var, v, 0);
}

static void start_proto_anim(lv_obj_t * btn)
{
    lv_anim_del(btn, _anim_proto_grad_cb);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, btn);
    lv_anim_set_exec_cb(&a, _anim_proto_grad_cb);
    lv_anim_set_values(&a, 100, 255); 
    lv_anim_set_time(&a, 1500); 
    lv_anim_set_playback_time(&a, 1500);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);
}

static void stop_proto_anim(lv_obj_t * btn)
{
    lv_anim_del(btn, _anim_proto_grad_cb);
    // 恢复默认渐变点
    lv_obj_set_style_bg_main_stop(btn, 0, 0);
    lv_obj_set_style_bg_grad_stop(btn, 255, 0);
}

// 入场动画回调
static void _anim_obj_y_cb(void * var, int32_t v) { lv_obj_set_style_translate_y((lv_obj_t*)var, v, 0); }
static void _anim_obj_x_cb(void * var, int32_t v) { lv_obj_set_style_translate_x((lv_obj_t*)var, v, 0); }

static void play_intro_anim(void)
{
    if(!g_panel_top || !g_panel_bottom || !g_panel_left || !g_panel_right) return;

    lv_anim_t a;
    lv_anim_init(&a);
    
    // Top
    lv_anim_set_var(&a, g_panel_top);
    lv_anim_set_values(&a, -150, 0);
    lv_anim_set_exec_cb(&a, _anim_obj_y_cb);
    lv_anim_set_time(&a, 800);
    lv_anim_set_path_cb(&a, lv_anim_path_overshoot);
    lv_anim_start(&a);

    // Bottom
    lv_anim_set_var(&a, g_panel_bottom);
    lv_anim_set_values(&a, 150, 0); 
    lv_anim_set_delay(&a, 100);
    lv_anim_start(&a);

    // Left
    lv_anim_set_var(&a, g_panel_left);
    lv_anim_set_values(&a, -150, 0); 
    lv_anim_set_exec_cb(&a, _anim_obj_x_cb);
    lv_anim_set_delay(&a, 200);
    lv_anim_start(&a);

    // Right
    lv_anim_set_var(&a, g_panel_right);
    lv_anim_set_values(&a, 150, 0); 
    lv_anim_set_delay(&a, 300);
    lv_anim_start(&a);
}

// =================================================================================
// 6. 事件处理
// =================================================================================

static void _tool_click_event(lv_event_t * e) 
{
    const Tool_App_t * tool = (const Tool_App_t *)lv_event_get_user_data(e);
    if(tool->page) UI_Manager_SwitchTo(tool->page, NULL);
    else UI_Manager_SwitchTo(&Page_Detail, (void*)tool->name);
}

static void _bento_click_event(lv_event_t * e) {
    const System_App_t * info = (const System_App_t *)lv_event_get_user_data(e);
    if(info->page) UI_Manager_SwitchTo(info->page, NULL);
    else UI_Manager_SwitchTo(&Page_Detail, (void*)info->name);
}

static void _proto_click_event(lv_event_t * e) {
    lv_obj_t * btn = lv_event_get_target(e);
    const Protocol_t * info = (const Protocol_t *)lv_event_get_user_data(e);
    
    int clicked_idx = -1;
    for(int i=0; i<5; i++) {
        if(info == &PROTOCOLS[i]) { clicked_idx = i; break; }
    }

    if (g_selected_proto_idx == clicked_idx) {
        lv_obj_clear_state(btn, LV_STATE_CHECKED);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0x222222), 0);
        lv_obj_set_style_bg_grad_dir(btn, LV_GRAD_DIR_NONE, 0);
        lv_obj_set_style_border_color(btn, lv_color_white(), 0);
        stop_proto_anim(btn);
        g_selected_proto_idx = -1; 
    } else {
        if(g_selected_proto_idx != -1) {
            lv_obj_t * prev_btn = g_proto_btns[g_selected_proto_idx];
            if(prev_btn && lv_obj_is_valid(prev_btn)) {
                lv_obj_clear_state(prev_btn, LV_STATE_CHECKED);
                lv_obj_set_style_bg_color(prev_btn, lv_color_hex(0x222222), 0);
                lv_obj_set_style_bg_grad_dir(prev_btn, LV_GRAD_DIR_NONE, 0);
                lv_obj_set_style_border_color(prev_btn, lv_color_white(), 0);
                stop_proto_anim(prev_btn);
            }
        }

        lv_obj_add_state(btn, LV_STATE_CHECKED);
        lv_obj_set_style_bg_color(btn, lv_color_hex(info->color_on), 0); 
        lv_obj_set_style_bg_grad_dir(btn, LV_GRAD_DIR_HOR, 0);
        lv_obj_set_style_border_color(btn, lv_color_hex(info->color_on), 0);
        
        lv_color_t c = lv_color_hex(info->color_on);
        lv_obj_set_style_bg_grad_color(btn, lv_color_darken(c, 50), 0);

        start_proto_anim(btn);
        g_selected_proto_idx = clicked_idx; 
    }
}

static void _core_click_event(lv_event_t * e) {
    g_power_on = !g_power_on;
    update_core_state_and_anim(g_power_on);
}

// =================================================================================
// 7. 组件构建工厂
// =================================================================================

static void create_bento_btn(lv_obj_t * parent, const System_App_t * info, int col, int row)
{
    lv_obj_t * btn = lv_btn_create(parent);
    lv_obj_add_style(btn, &style_bento, 0);
    lv_obj_add_style(btn, &style_pressed, LV_STATE_PRESSED);
    
    // [修复] 填满 Grid 单元格
    lv_obj_set_size(btn, LV_PCT(100), LV_PCT(100));
    lv_obj_set_grid_cell(btn, LV_GRID_ALIGN_STRETCH, col, info->col_span, LV_GRID_ALIGN_STRETCH, row, 1);

    lv_obj_set_style_bg_color(btn, lv_color_hex(info->color_start), 0);
    lv_obj_set_style_bg_grad_color(btn, lv_color_hex(info->color_end), 0);
    lv_obj_set_style_bg_grad_dir(btn, LV_GRAD_DIR_HOR, 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(info->color_start), 0);
    
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(btn, 8, 0);

    lv_obj_t * icon = lv_label_create(btn);
    lv_label_set_text(icon, info->icon);
    lv_obj_set_style_text_color(icon, lv_color_white(), 0);
    
    lv_obj_t * label = lv_label_create(btn);
    lv_label_set_text(label, info->name);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);

    if(col == 1) { 
        lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW); 
        lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
        lv_obj_set_style_pad_column(btn, 10, 0);
    } else {
        lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
    }
    
    lv_obj_add_event_cb(btn, _bento_click_event, LV_EVENT_CLICKED, (void*)info);
}

static void build_left_panel(lv_obj_t * parent)
{
    g_panel_left = lv_obj_create(parent);
    lv_obj_set_grid_cell(g_panel_left, LV_GRID_ALIGN_STRETCH, 0, 1, LV_GRID_ALIGN_STRETCH, 1, 1);
    
    // 强制尺寸 100%
    lv_obj_set_size(g_panel_left, LV_PCT(100), LV_PCT(100));
    
    lv_obj_set_style_bg_opa(g_panel_left, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(g_panel_left, 0, 0);
    lv_obj_set_style_pad_all(g_panel_left, 0, 0);
    lv_obj_clear_flag(g_panel_left, LV_OBJ_FLAG_CLICKABLE);
    
    lv_obj_set_flex_flow(g_panel_left, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(g_panel_left, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    for(int i=0; i<5; i++) {
        lv_obj_t * btn = lv_btn_create(g_panel_left);
        lv_obj_set_size(btn, 90, 44);
        lv_obj_add_style(btn, &style_small, 0);
        lv_obj_add_style(btn, &style_pressed, LV_STATE_PRESSED);
        
        g_proto_btns[i] = btn; 

        lv_obj_t * l = lv_label_create(btn);
        lv_label_set_text(l, PROTOCOLS[i].name);
        lv_obj_center(l);
        lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(l, lv_color_hex(0xAAAAAA), 0);
        
        if (i == g_selected_proto_idx) {
            lv_obj_add_state(btn, LV_STATE_CHECKED);
            lv_obj_set_style_bg_color(btn, lv_color_hex(PROTOCOLS[i].color_on), 0);
            lv_obj_set_style_bg_grad_dir(btn, LV_GRAD_DIR_HOR, 0);
            lv_color_t c = lv_color_hex(PROTOCOLS[i].color_on);
            lv_obj_set_style_bg_grad_color(btn, lv_color_darken(c, 50), 0);
            lv_obj_set_style_border_color(btn, lv_color_hex(PROTOCOLS[i].color_on), 0);
            start_proto_anim(btn);
        }

        lv_obj_add_event_cb(btn, _proto_click_event, LV_EVENT_CLICKED, (void*)&PROTOCOLS[i]);
    }
}

static void build_right_panel(lv_obj_t * parent)
{
    g_panel_right = lv_obj_create(parent);
    lv_obj_set_grid_cell(g_panel_right, LV_GRID_ALIGN_STRETCH, 2, 1, LV_GRID_ALIGN_STRETCH, 1, 1);
    
    lv_obj_set_size(g_panel_right, LV_PCT(100), LV_PCT(100));
    
    lv_obj_set_style_bg_opa(g_panel_right, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(g_panel_right, 0, 0);
    lv_obj_set_style_pad_all(g_panel_right, 0, 0);
    lv_obj_clear_flag(g_panel_right, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_set_flex_flow(g_panel_right, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(g_panel_right, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    for(int i=0; i<5; i++) {
        lv_obj_t * btn = lv_btn_create(g_panel_right);
        lv_obj_set_size(btn, 90, 44);
        lv_obj_add_style(btn, &style_small, 0);
        lv_obj_add_style(btn, &style_pressed, LV_STATE_PRESSED);
        
        lv_obj_set_style_bg_color(btn, lv_color_hex(TOOLS[i].color), LV_STATE_PRESSED);
        
        lv_obj_t * icon = lv_label_create(btn);
        lv_label_set_text(icon, TOOLS[i].icon);
        lv_obj_center(icon);
        lv_obj_set_style_text_font(icon, &lv_font_montserrat_20, 0);
        lv_obj_set_style_text_color(icon, lv_color_white(), 0);
        
        lv_obj_add_event_cb(btn, _tool_click_event, LV_EVENT_CLICKED, (void*)&TOOLS[i]);
    }
}

static void build_core(lv_obj_t * parent)
{
    g_core_btn = lv_btn_create(parent);
    lv_obj_add_style(g_core_btn, &style_core, 0);
    lv_obj_set_grid_cell(g_core_btn, LV_GRID_ALIGN_CENTER, 1, 1, LV_GRID_ALIGN_CENTER, 1, 1);
    lv_obj_set_size(g_core_btn, 180, 180); 

    lv_obj_set_flex_flow(g_core_btn, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(g_core_btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    g_core_icon = lv_label_create(g_core_btn);
    lv_label_set_text(g_core_icon, LV_SYMBOL_POWER);
    lv_obj_set_style_text_font(g_core_icon, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(g_core_icon, lv_color_white(), 0);

    lv_obj_t * label = lv_label_create(g_core_btn);
    lv_label_set_text(label, "CORE");
    lv_obj_set_style_text_font(label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_letter_space(label, 3, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    // [修复] 补全参数 (obj, opa, state)
    lv_obj_set_style_text_opa(label, 200, 0);

    g_core_status = lv_label_create(g_core_btn);
    lv_label_set_text(g_core_status, "STANDBY");
    lv_obj_set_style_text_font(g_core_status, &lv_font_montserrat_16, 0);
    lv_obj_set_style_translate_y(g_core_status, 10, 0); 

    lv_obj_add_event_cb(g_core_btn, _core_click_event, LV_EVENT_CLICKED, NULL);

    update_core_state_and_anim(g_power_on);
}

// =================================================================================
// 8. 页面初始化 (入口)
// =================================================================================
static void Init(void *params)
{
    (void)params;
    _init_styles();

    // 1. 创建黑色背景
    g_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(g_scr, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(g_scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(g_scr, LV_OBJ_FLAG_SCROLLABLE);

    // 2. 创建主网格容器
    lv_obj_t * cont = lv_obj_create(g_scr);
    lv_obj_set_size(cont, 460, 460);
    lv_obj_center(cont);
    lv_obj_set_style_bg_opa(cont, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(cont, 0, 0);
    lv_obj_clear_flag(cont, LV_OBJ_FLAG_SCROLLABLE); 
    lv_obj_clear_flag(cont, LV_OBJ_FLAG_CLICKABLE);
    
    // 主 Grid 定义
    static lv_coord_t col_dsc[] = {90, 240, 90, LV_GRID_TEMPLATE_LAST};
    static lv_coord_t row_dsc[] = {90, 240, 90, LV_GRID_TEMPLATE_LAST};

    lv_obj_set_layout(cont, LV_LAYOUT_GRID);
    lv_obj_set_style_grid_column_dsc_array(cont, col_dsc, 0);
    lv_obj_set_style_grid_row_dsc_array(cont, row_dsc, 0);
    
    lv_obj_set_style_pad_all(cont, 10, 0);
    lv_obj_set_style_pad_column(cont, 10, 0); 
    lv_obj_set_style_pad_row(cont, 10, 0);

    // --- 3. 构建布局 ---
    
    // 3.1 Top Panel (带内部 Grid)
    g_panel_top = lv_obj_create(cont);
    lv_obj_set_grid_cell(g_panel_top, LV_GRID_ALIGN_STRETCH, 0, 3, LV_GRID_ALIGN_STRETCH, 0, 1);
    lv_obj_set_size(g_panel_top, LV_PCT(100), LV_PCT(100)); // 填满
    lv_obj_set_style_bg_opa(g_panel_top, LV_OPA_TRANSP, 0); 
    lv_obj_set_style_border_width(g_panel_top, 0, 0); 
    lv_obj_set_style_pad_all(g_panel_top, 0, 0); 
    lv_obj_clear_flag(g_panel_top, LV_OBJ_FLAG_CLICKABLE);
    
    // Top 内部 Grid [修复] 使用 FR(1) 解决塌陷
    static lv_coord_t sub_col_dsc[] = {90, 240, 90, LV_GRID_TEMPLATE_LAST};
    static lv_coord_t sub_row_dsc[] = {LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST}; 
    lv_obj_set_layout(g_panel_top, LV_LAYOUT_GRID);
    lv_obj_set_style_grid_column_dsc_array(g_panel_top, sub_col_dsc, 0);
    lv_obj_set_style_grid_row_dsc_array(g_panel_top, sub_row_dsc, 0);
    lv_obj_set_style_pad_column(g_panel_top, 10, 0); 
    
    create_bento_btn(g_panel_top, &TOP_APPS[0], 0, 0);
    create_bento_btn(g_panel_top, &TOP_APPS[1], 1, 0);
    create_bento_btn(g_panel_top, &TOP_APPS[2], 2, 0);

    // 3.2 Middle Row
    build_left_panel(cont);
    build_core(cont);
    build_right_panel(cont);

    // 3.3 Bottom Panel (带内部 Grid)
    g_panel_bottom = lv_obj_create(cont);
    lv_obj_set_grid_cell(g_panel_bottom, LV_GRID_ALIGN_STRETCH, 0, 3, LV_GRID_ALIGN_STRETCH, 2, 1);
    lv_obj_set_size(g_panel_bottom, LV_PCT(100), LV_PCT(100)); 
    lv_obj_set_style_bg_opa(g_panel_bottom, LV_OPA_TRANSP, 0); 
    lv_obj_set_style_border_width(g_panel_bottom, 0, 0); 
    lv_obj_set_style_pad_all(g_panel_bottom, 0, 0); 
    lv_obj_clear_flag(g_panel_bottom, LV_OBJ_FLAG_CLICKABLE);
    
    // Bottom 内部 Layout
    lv_obj_set_layout(g_panel_bottom, LV_LAYOUT_GRID);
    lv_obj_set_style_grid_column_dsc_array(g_panel_bottom, sub_col_dsc, 0);
    lv_obj_set_style_grid_row_dsc_array(g_panel_bottom, sub_row_dsc, 0);
    lv_obj_set_style_pad_column(g_panel_bottom, 10, 0);
    
    create_bento_btn(g_panel_bottom, &BOTTOM_APPS[0], 0, 0);
    create_bento_btn(g_panel_bottom, &BOTTOM_APPS[1], 1, 0);
    create_bento_btn(g_panel_bottom, &BOTTOM_APPS[2], 2, 0);

    // 4. 播放入场动画
    play_intro_anim();
}

static void Enter(void) { if (g_scr) lv_scr_load(g_scr); }
static void Exit(void) 
{ 
    lv_anim_del(g_core_btn, NULL);
    for(int i=0; i<5; i++) {
        if(g_proto_btns[i]) lv_anim_del(g_proto_btns[i], NULL);
    }
    if (g_scr) { lv_obj_del(g_scr); g_scr = NULL; } 
    
    // 清空指针
    g_core_btn = NULL; 
    g_panel_top = NULL; 
    g_panel_bottom = NULL; 
    g_panel_left = NULL; 
    g_panel_right = NULL;
}

const UI_Page_t Page_Launcher = {
    .name = "Launcher",
    .init = Init,
    .enter = Enter,
    .exit = Exit
};