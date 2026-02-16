#include "ui_manager.h"
#include "ui_statusbar.h"
#include "lvgl.h"
#include <stdio.h>

extern const UI_Page_t Page_Launcher;

static void navbar_event_cb(lv_event_t *e)
{
    int type = (int)(intptr_t)lv_event_get_user_data(e);
    switch(type) {
        case 1: UI_Manager_GoBack(); break;
        case 2: UI_Manager_SwitchTo(&Page_Launcher, NULL); break;
        case 3: UI_StatusBar_Toggle(); break;
    }
}

static void create_nav_btn(lv_obj_t *parent, const char *icon, int type)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 80, 50);
    
    // 基础样式：透明背景，圆角
    lv_obj_set_style_bg_opa(btn, LV_OPA_TRANSP, 0);
    lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0); 

    // ==========================================
    // ?? [按压扩散效果] 修正版
    // ==========================================
    
    // 1. 定义哪些属性需要过渡动画 (这里我们选轮廓宽度和偏移)
    static const lv_style_prop_t props[] = {
        LV_STYLE_OUTLINE_WIDTH, 
        LV_STYLE_OUTLINE_PAD, 
        LV_STYLE_OUTLINE_OPA, // 加上透明度过渡更丝滑
        0
    };

    // 2. 初始化过渡描述符
    static lv_style_transition_dsc_t trans_dsc;
    lv_style_transition_dsc_init(&trans_dsc, props, lv_anim_path_ease_out, 200, 0, NULL);

    // 3. 将过渡效果应用到 PRESSED 状态
    lv_obj_set_style_transition(btn, &trans_dsc, LV_STATE_PRESSED);

    // 4. 设置按下时的扩散目标值
    lv_obj_set_style_outline_color(btn, lv_color_hex(0x00FFFF), LV_STATE_PRESSED);
    lv_obj_set_style_outline_width(btn, 12, LV_STATE_PRESSED); // 扩散宽度
    lv_obj_set_style_outline_pad(btn, 8, LV_STATE_PRESSED);   // 扩散半径
    lv_obj_set_style_outline_opa(btn, LV_OPA_COVER, LV_STATE_PRESSED);

    // 5. 设置平时(默认状态)的轮廓为 0，且透明
    lv_obj_set_style_outline_width(btn, 0, 0);
    lv_obj_set_style_outline_pad(btn, 0, 0);
    lv_obj_set_style_outline_opa(btn, LV_OPA_0, 0);

    // --- 图标内容不变 ---
    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, icon);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(0x606060), 0);
    lv_obj_set_style_text_color(label, lv_color_hex(0x00FFFF), LV_STATE_PRESSED);
    lv_obj_center(label);
    
    lv_obj_add_event_cb(btn, navbar_event_cb, LV_EVENT_CLICKED, (void*)type);
}
void UI_NavBar_Init(void)
{
    lv_obj_t *bar = lv_obj_create(lv_layer_sys());
    
    lv_obj_set_size(bar, LV_PCT(100), 50);
    lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, 0);
    
    // 样式：纯黑，不透明 (用于遮挡底部内容)
    lv_obj_set_style_bg_color(bar, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_0, 0);
    
    // [关键修改] 移除所有边框！
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_radius(bar, 0, 0);

    // 布局
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    create_nav_btn(bar, LV_SYMBOL_LEFT, 1);
    create_nav_btn(bar, LV_SYMBOL_HOME, 2);
    create_nav_btn(bar, LV_SYMBOL_LIST, 3);

    printf(">> [UI] Stealth NavBar Initialized.\r\n");
}