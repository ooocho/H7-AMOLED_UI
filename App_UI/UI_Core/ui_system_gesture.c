#include "ui_manager.h"
#include "ui_statusbar.h"
#include <stdio.h>

// ==========================================
// 配置：感应区尺寸
// ==========================================
// 宽度给够！H7的屏幕很大，50px 才好摸到
#define SIDE_BAR_WIDTH   50  
#define TOP_BAR_HEIGHT   40

// ==========================================
// 通用手势回调
// ==========================================
static void gesture_event_cb(lv_event_t *e)
{
    // 获取是谁触发的 (1:左, 2:右, 3:顶)
    int type = (int)(intptr_t)lv_event_get_user_data(e);
    
    // 获取手势方向
    lv_indev_t *indev = lv_indev_get_act();
    if (!indev) return;
    lv_dir_t dir = lv_indev_get_gesture_dir(indev);

    printf(">> [Gesture] Type: %d, Dir: %d\r\n", type, dir);

    switch(type) {
        case 1: // 左边缘
            if (dir == LV_DIR_RIGHT) {
                printf(">> [Action] Back (Left -> Right)\r\n");
                UI_Manager_GoBack();
            }
            break;
            
        case 2: // 右边缘
            if (dir == LV_DIR_LEFT) {
                printf(">> [Action] Back (Right -> Left)\r\n");
                UI_Manager_GoBack();
            }
            break;
            
        case 3: // 顶边缘
            if (dir == LV_DIR_BOTTOM) {
                printf(">> [Action] Show StatusBar\r\n");
                UI_StatusBar_Show(true);
            }
            else if (dir == LV_DIR_TOP) {
                UI_StatusBar_Show(false);
            }
            break;
    }
}

// ==========================================
// 初始化：建立“隐形窗框”
// ==========================================
void UI_System_Gesture_Init(void)
{
    // 挂在 sys_layer (最高层)，保证不被页面遮挡
    lv_obj_t *parent = lv_layer_sys();

    // --- 1. 左边栏 ---
    lv_obj_t *bar_left = lv_obj_create(parent);
    lv_obj_set_size(bar_left, SIDE_BAR_WIDTH, LV_PCT(100));
    lv_obj_align(bar_left, LV_ALIGN_LEFT_MID, 0, 0);
    
    // 样式：完全透明，无边框
    lv_obj_set_style_bg_opa(bar_left, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(bar_left, 0, 0);
    lv_obj_set_style_radius(bar_left, 0, 0);
    
    // [关键点 1]：禁止滚动！防止和页面的滚动冲突
    lv_obj_clear_flag(bar_left, LV_OBJ_FLAG_SCROLLABLE);
    
    // [关键点 2]：必须开启点击！否则它就是空气！
    lv_obj_add_flag(bar_left, LV_OBJ_FLAG_CLICKABLE);
    
    // 绑定事件
    lv_obj_add_event_cb(bar_left, gesture_event_cb, LV_EVENT_GESTURE, (void*)1);


    // --- 2. 右边栏 ---
    lv_obj_t *bar_right = lv_obj_create(parent);
    lv_obj_set_size(bar_right, SIDE_BAR_WIDTH, LV_PCT(100));
    lv_obj_align(bar_right, LV_ALIGN_RIGHT_MID, 0, 0);
    
    lv_obj_set_style_bg_opa(bar_right, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(bar_right, 0, 0);
    lv_obj_set_style_radius(bar_right, 0, 0);
    
    lv_obj_clear_flag(bar_right, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(bar_right, LV_OBJ_FLAG_CLICKABLE); // <--- 重点
    
    lv_obj_add_event_cb(bar_right, gesture_event_cb, LV_EVENT_GESTURE, (void*)2);


    // --- 3. 顶边栏 ---
    lv_obj_t *bar_top = lv_obj_create(parent);
    lv_obj_set_size(bar_top, LV_PCT(100), TOP_BAR_HEIGHT);
    lv_obj_align(bar_top, LV_ALIGN_TOP_MID, 0, 0);
    
    lv_obj_set_style_bg_opa(bar_top, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(bar_top, 0, 0);
    
    lv_obj_clear_flag(bar_top, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(bar_top, LV_OBJ_FLAG_CLICKABLE); // <--- 重点
    
    lv_obj_add_event_cb(bar_top, gesture_event_cb, LV_EVENT_GESTURE, (void*)3);

    printf(">> [UI] Window-Frame Gestures Activated (Safe Mode).\r\n");
}